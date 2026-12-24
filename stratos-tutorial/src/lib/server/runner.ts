// Everything about running a visitor's program: where projects live, which ids are valid,
// the sandbox the interpreter runs in, the per-address rate limit, and clearing out old
// projects. Visitors can submit any program, so each of these is a limit on what one can do.
import { execFile, execFileSync } from 'node:child_process';
import { existsSync } from 'node:fs';
import { readdir, rm, stat } from 'node:fs/promises';
import { dirname, join, resolve } from 'node:path';
import { promisify } from 'node:util';

export const execFileAsync = promisify(execFile);

// The interpreter built by src/build.sh (build.ps1 on Windows). Set STRATOS_BIN to use another binary.
export const STRATOS_EXECUTABLE_PATH = resolve(
	process.env.STRATOS_BIN ??
		(process.platform === 'win32' ? '../src/build/stratos.exe' : '../src/build/stratos')
);
export const TEMP_PROJECTS_DIR = resolve(process.cwd(), 'temp_projects');
const REPO_ROOT = resolve(process.cwd(), '..');

// Ids are made by the step page and stored in a cookie. The id becomes a folder name and a
// program argument, so anything that is not exactly this shape is refused.
export const PROJECT_ID_PATTERN = /^user_project_[0-9a-f]{16}$/;

// The interpreter sees none of the server's environment (it may hold secrets).
// STRATOS_STD tells the interpreter where the standard library is, so a binary that does
// not sit at src/build/ (STRATOS_BIN) can still resolve `use math;` and the like.
const CLEAN_ENV = {
	PATH: '/usr/local/bin:/usr/bin:/bin',
	HOME: '/tmp',
	LANG: 'C.UTF-8',
	STRATOS_STD: process.env.STRATOS_STD ?? join(REPO_ROOT, 'std'),
	// Visitors' code may not start other programs: os.exec, os.system, os.spawn refuse.
	STRATOS_NO_EXEC: '1',
	// ...and may not open sockets, even where the sandbox is unavailable.
	STRATOS_NO_NET: '1'
};

const MEMORY_LIMIT_BYTES = Number(process.env.TUTORIAL_MEMORY_LIMIT_MB ?? 1024) * 1024 * 1024;
const FILE_SIZE_LIMIT_BYTES = 8 * 1024 * 1024;

// --- Sandbox ---------------------------------------------------------------------------
// On Linux the interpreter runs inside bubblewrap (bwrap): no network, its own process
// tree (killing the sandbox kills everything started inside it), a read-only view of the
// system with /home, /root and /tmp hidden, and write access to its own project only.
// TUTORIAL_SANDBOX: "auto" (default; use it when it works), "require" (refuse to run code
// without it; use this on a public server), or "off".
type SandboxMode = 'bwrap' | 'none';
const sandboxSetting = process.env.TUTORIAL_SANDBOX ?? 'auto';

function bwrapArgs(projectPath: string | null): string[] {
	const args = [
		'--unshare-all', '--die-with-parent', '--new-session',
		'--ro-bind', '/', '/',
		'--dev', '/dev', '--proc', '/proc',
		'--tmpfs', '/tmp', '--tmpfs', '/home', '--tmpfs', '/root',
		// the repository (interpreter and standard library), read-only
		'--ro-bind', REPO_ROOT, REPO_ROOT
	];
	if (!STRATOS_EXECUTABLE_PATH.startsWith(REPO_ROOT + '/')) {
		args.push('--ro-bind', dirname(STRATOS_EXECUTABLE_PATH), dirname(STRATOS_EXECUTABLE_PATH));
	}
	// other visitors' projects are hidden; this one is writable
	args.push('--tmpfs', TEMP_PROJECTS_DIR);
	if (projectPath) args.push('--bind', projectPath, projectPath);
	args.push('--chdir', TEMP_PROJECTS_DIR);
	return args;
}

function detectSandbox(): SandboxMode {
	if (sandboxSetting === 'off' || process.platform !== 'linux') return 'none';
	try {
		execFileSync('bwrap', [...bwrapArgs(null), '--', '/bin/true'], { stdio: 'ignore', timeout: 5000 });
		return 'bwrap';
	} catch {
		return 'none';
	}
}

let prlimitAvailable = false;
if (process.platform === 'linux') {
	try {
		execFileSync('prlimit', ['--version'], { stdio: 'ignore' });
		prlimitAvailable = true;
	} catch {
		prlimitAvailable = false;
	}
}

export const sandboxMode: SandboxMode = detectSandbox();
export const sandboxRequiredButMissing = sandboxSetting === 'require' && sandboxMode === 'none';
console.log(
	`[tutorial] code runs: sandbox=${sandboxMode}${sandboxRequiredButMissing ? ' (REQUIRED BUT UNAVAILABLE: runs are refused)' : ''}, ` +
		`memory limit=${prlimitAvailable ? MEMORY_LIMIT_BYTES / 1024 / 1024 + ' MB' : 'none'}`
);

/** The command that runs `stratos run <projectId>` under every limit this machine offers. */
export function runCommand(projectId: string): { file: string; args: string[]; env: Record<string, string> } {
	let file = STRATOS_EXECUTABLE_PATH;
	let args = ['run', projectId];
	if (prlimitAvailable) {
		args = [`--as=${MEMORY_LIMIT_BYTES}`, `--fsize=${FILE_SIZE_LIMIT_BYTES}`, '--core=0', '--', file, ...args];
		file = 'prlimit';
	}
	if (sandboxMode === 'bwrap') {
		args = [...bwrapArgs(join(TEMP_PROJECTS_DIR, projectId)), '--', file, ...args];
		file = 'bwrap';
	}
	return { file, args, env: CLEAN_ENV };
}

/** Creates the visitor's project with `stratos new`, without a shell. */
export async function createProject(projectId: string): Promise<void> {
	if (!PROJECT_ID_PATTERN.test(projectId)) throw new Error('Invalid project id');
	if (existsSync(join(TEMP_PROJECTS_DIR, projectId))) return;
	await execFileAsync(STRATOS_EXECUTABLE_PATH, ['new', projectId], {
		cwd: TEMP_PROJECTS_DIR,
		timeout: 10_000,
		env: CLEAN_ENV
	});
}

// --- Rate limit ------------------------------------------------------------------------
const RATE_WINDOW_MS = 60_000;
const RATE_MAX_RUNS = Number(process.env.TUTORIAL_RUNS_PER_MINUTE ?? 30);
const recentRuns = new Map<string, number[]>();

/** Records a run for this address. Returns false when it has used up its runs for the minute. */
export function allowRun(address: string, now = Date.now()): boolean {
	const times = (recentRuns.get(address) ?? []).filter((t) => now - t < RATE_WINDOW_MS);
	if (times.length >= RATE_MAX_RUNS) {
		recentRuns.set(address, times);
		return false;
	}
	times.push(now);
	recentRuns.set(address, times);
	if (recentRuns.size > 10_000) {
		for (const [key, value] of recentRuns) {
			if (value.every((t) => now - t >= RATE_WINDOW_MS)) recentRuns.delete(key);
		}
	}
	return true;
}

// --- Old projects ----------------------------------------------------------------------
// Every visitor gets a project folder. Those not used for a day are removed; the step page
// makes a fresh one if the visitor comes back.
const PROJECT_TTL_MS = Number(process.env.TUTORIAL_PROJECT_TTL_HOURS ?? 24) * 60 * 60 * 1000;
const CLEANUP_INTERVAL_MS = 10 * 60 * 1000;
let lastCleanup = 0;

export async function removeOldProjects(keep?: string, now = Date.now()): Promise<number> {
	if (now - lastCleanup < CLEANUP_INTERVAL_MS) return 0;
	lastCleanup = now;
	let removed = 0;
	let names: string[] = [];
	try {
		names = await readdir(TEMP_PROJECTS_DIR);
	} catch {
		return 0;
	}
	for (const name of names) {
		// only folders this app made; anything else in the directory is left alone
		if (!PROJECT_ID_PATTERN.test(name) || name === keep) continue;
		const path = join(TEMP_PROJECTS_DIR, name);
		try {
			const used = await stat(join(path, 'src', 'main.st')).catch(() => stat(path));
			if (now - used.mtimeMs > PROJECT_TTL_MS) {
				await rm(path, { recursive: true, force: true });
				removed++;
			}
		} catch {
			// vanished or unreadable: skip it
		}
	}
	return removed;
}
