import { json } from '@sveltejs/kit';
import type { RequestHandler } from './$types';
import { writeFile } from 'node:fs/promises';
import { join } from 'node:path';
import {
    PROJECT_ID_PATTERN,
    TEMP_PROJECTS_DIR,
    allowRun,
    execFileAsync,
    removeOldProjects,
    runCommand,
    sandboxRequiredButMissing
} from '$lib/server/runner';

// Limits on a run. Anyone who can reach this endpoint can submit any program, including
// one that never ends, so every run is bounded in time, output and number.
const RUN_TIMEOUT_MS = 5_000;           // wall-clock limit; the process is killed after it
const MAX_OUTPUT_BYTES = 256 * 1024;    // stdout or stderr beyond this kills the process
const MAX_CODE_BYTES = 64 * 1024;       // largest program accepted
const MAX_CONCURRENT_RUNS = 4;          // across all visitors

let activeRuns = 0;
const runningProjects = new Set<string>();

export const POST: RequestHandler = async ({ request, getClientAddress }) => {
    try {
        const { code, projectId } = await request.json();

        if (typeof code !== 'string' || typeof projectId !== 'string') {
            return json({ error: 'Invalid request body: code and projectId must be strings' }, { status: 400 });
        }

        if (sandboxRequiredButMissing) {
            return json({ error: 'Running code is switched off: the server\'s sandbox is unavailable.' }, { status: 503 });
        }
        let address = 'unknown';
        try {
            address = getClientAddress();
        } catch {
            // no address available (some adapters): everyone shares one allowance
        }
        if (!allowRun(address)) {
            return json({ error: 'Too many runs. Wait a minute and try again.' }, { status: 429 });
        }
        if (!PROJECT_ID_PATTERN.test(projectId)) {
            return json({ error: 'Invalid project id' }, { status: 400 });
        }
        if (Buffer.byteLength(code, 'utf8') > MAX_CODE_BYTES) {
            return json({ error: `Program is too large (limit ${MAX_CODE_BYTES / 1024} KB)` }, { status: 413 });
        }
        // One run at a time per visitor, and a cap overall
        if (runningProjects.has(projectId)) {
            return json({ error: 'Your previous run is still going. Wait for it to finish.' }, { status: 429 });
        }
        if (activeRuns >= MAX_CONCURRENT_RUNS) {
            return json({ error: 'The server is busy. Try again in a few seconds.' }, { status: 503 });
        }

        const projectPath = join(TEMP_PROJECTS_DIR, projectId);

        let stdout = '';
        let stderr = '';
        let exitCode = 0;

        activeRuns++;
        runningProjects.add(projectId);
        try {
            // The project already exists, created by +page.server.ts. Overwrite its program.
            await writeFile(join(projectPath, 'src', 'main.st'), code);

            // execFile runs the interpreter directly, with no shell, so nothing in the
            // request can be interpreted as a command.
            const command = runCommand(projectId);
            const result = await execFileAsync(command.file, command.args, {
                cwd: TEMP_PROJECTS_DIR,
                env: command.env,
                timeout: RUN_TIMEOUT_MS,
                killSignal: 'SIGKILL',
                maxBuffer: MAX_OUTPUT_BYTES
            });
            stdout = result.stdout;
            stderr = result.stderr;
        } catch (error: any) {
            stdout = error.stdout || '';
            if (error.killed && error.code !== 'ERR_CHILD_PROCESS_STDIO_MAXBUFFER') {
                stderr = `Stopped: the program ran longer than ${RUN_TIMEOUT_MS / 1000} seconds. Check for a loop that never ends.`;
                exitCode = 124;
            } else if (error.code === 'ERR_CHILD_PROCESS_STDIO_MAXBUFFER') {
                stdout = stdout.slice(0, 4000);
                stderr = `Stopped: the program printed more than ${MAX_OUTPUT_BYTES / 1024} KB of output. Check for a loop that never ends.`;
                exitCode = 124;
            } else {
                stderr = error.stderr || error.message;
                exitCode = typeof error.code === 'number' ? error.code : 1;
            }
        } finally {
            activeRuns--;
            runningProjects.delete(projectId);
            // housekeeping; never delays or fails the response
            removeOldProjects(projectId).catch(() => {});
        }

        return json({ stdout, stderr, exitCode });
    } catch (e: any) {
        console.error('API error:', e);
        return json({ error: 'Internal server error', details: e.message }, { status: 500 });
    }
};