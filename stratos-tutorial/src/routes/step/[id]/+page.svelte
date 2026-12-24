<script lang="ts">
	import TutorialLayout from '$lib/components/TutorialLayout.svelte';
	import MonacoEditor from '$lib/components/MonacoEditor.svelte';
	import { goto } from '$app/navigation';
	import { onMount } from 'svelte';

	export let data;

	// The documentation site is a separate app (docs/). Set VITE_DOCS_URL when deploying.
	const docsUrl = import.meta.env.VITE_DOCS_URL ?? 'http://localhost:8001/';
	
	// Reactive declarations to update when data (step) changes
	$: projectId = data.projectId;
	$: step = data.step;
	$: totalSteps = data.totalSteps;
	$: steps = data.steps as { id: number; title: string }[];
	let code = '';

	// Load a step's starting code and clear the output only when moving to another step,
	// not whenever the page data is refreshed: that would discard the reader's edits and output.
	let loadedStepId: number | null = null;
	$: if (step && step.id !== loadedStepId) {
		loadedStepId = step.id;
		code = step.initialCode;
		output = '';
		error = '';
		exitCode = null;
	}

	let output = '';
	let error = '';
	let exitCode: number | null = null;
	let isLoading = false;

	// Terminal colour codes (the log module writes them) mean nothing in a web page
	function stripAnsi(text: string): string {
		return (text ?? '').replace(/\x1b\[[0-9;]*[A-Za-z]/g, '');
	}

	async function runCode() {
		isLoading = true;
		output = '';
		error = '';
		exitCode = null;

		try {
			const response = await fetch('/api/run', {
				method: 'POST',
				headers: {
					'Content-Type': 'application/json'
				},
				body: JSON.stringify({ code, projectId })
			});

			const result = await response.json();

			if (response.ok) {
				output = stripAnsi(result.stdout);
				error = stripAnsi(result.stderr);
				exitCode = result.exitCode;
			} else {
				error = result.error || 'Unknown API error';
				if (result.details) {
					error += `: ${result.details}`;
				}
				exitCode = result.exitCode || 1;
			}
		} catch (e: any) {
			error = `Failed to connect to server: ${e.message}`;
			exitCode = 1;
		} finally {
			isLoading = false;
		}
	}

	function goNext() {
		if (step.id < totalSteps) {
			goto(`/step/${step.id + 1}`);
		}
	}

	function goPrev() {
		if (step.id > 1) {
			goto(`/step/${step.id - 1}`);
		}
	}

	// --- Theme ---------------------------------------------------------------
	// app.html sets data-theme on <html> before first paint (saved choice, else the system
	// setting); this keeps the button and the editor in step with it.
	const THEME_KEY = 'stratos-tutorial-theme';
	let theme: 'light' | 'dark' = 'dark';

	onMount(() => {
		theme = document.documentElement.dataset.theme === 'light' ? 'light' : 'dark';
	});

	function toggleTheme() {
		theme = theme === 'dark' ? 'light' : 'dark';
		document.documentElement.dataset.theme = theme;
		try {
			localStorage.setItem(THEME_KEY, theme);
		} catch {
			// storage unavailable: the choice lasts for this page only
		}
		(window as any).__stratosEditorTheme?.(theme);
	}

	// --- Table of contents -------------------------------------------------
	// Steps titled "Variables - Immutable (val)" belong to the section "Variables";
	// consecutive steps with the same prefix are grouped under it.
	type Entry = { id: number; title: string; label: string };
	type Section = { name: string; entries: Entry[] };

	function sectionOf(title: string) {
		const cut = title.indexOf(' - ');
		return cut === -1 ? title : title.slice(0, cut);
	}

	function buildSections(list: { id: number; title: string }[], filter: string): Section[] {
		const needle = filter.trim().toLowerCase();
		const sections: Section[] = [];
		for (const s of list) {
			if (needle && !s.title.toLowerCase().includes(needle) && String(s.id) !== needle) continue;
			const name = sectionOf(s.title);
			const label = s.title === name ? s.title : s.title.slice(name.length + 3);
			const last = sections[sections.length - 1];
			if (last && last.name === name) last.entries.push({ ...s, label });
			else sections.push({ name, entries: [{ ...s, label }] });
		}
		return sections;
	}

	let contentsOpen = false;
	let query = '';
	let searchInput: HTMLInputElement;
	let visited: number[] = [];

	$: sections = buildSections(steps ?? [], query);
	$: currentSection = sectionOf(step.title);
	$: progress = Math.round((step.id / totalSteps) * 100);

	// Remember which steps were opened, so the contents list can show progress
	const VISITED_KEY = 'stratos-tutorial-visited';
	let mounted = false;
	onMount(() => {
		try {
			visited = JSON.parse(localStorage.getItem(VISITED_KEY) ?? '[]');
		} catch {
			visited = [];
		}
		mounted = true;
	});
	$: if (mounted && step && !visited.includes(step.id)) {
		visited = [...visited, step.id];
		try {
			localStorage.setItem(VISITED_KEY, JSON.stringify(visited));
		} catch {
			// storage unavailable: progress marks just do not persist
		}
	}

	async function openContents() {
		contentsOpen = true;
		query = '';
		// wait for the panel to render, then focus the search box
		setTimeout(() => searchInput?.focus(), 0);
	}

	function closeContents() {
		contentsOpen = false;
	}

	function handleKeydown(event: KeyboardEvent) {
		if ((event.ctrlKey || event.metaKey) && event.key === 'Enter') {
			event.preventDefault();
			if (!isLoading) runCode();
		} else if ((event.ctrlKey || event.metaKey) && event.key.toLowerCase() === 'k') {
			event.preventDefault();
			contentsOpen ? closeContents() : openContents();
		} else if (event.key === 'Escape' && contentsOpen) {
			closeContents();
		}
	}
</script>

<svelte:head>
	<title>{step.title} · Stratos Tutorial</title>
</svelte:head>

<svelte:window onkeydown={handleKeydown} />

{#if contentsOpen}
	<!-- Contents panel: jump to any step -->
	<div class="fixed inset-0 z-40 flex">
		<nav
			class="flex h-full w-full max-w-sm flex-col border-r border-slate-800 bg-slate-900 text-slate-100 shadow-2xl"
			aria-label="Tutorial contents"
		>
			<div class="flex items-center justify-between border-b border-slate-800 px-4 py-3">
				<h2 class="text-sm font-semibold tracking-wide text-teal-300 uppercase">Contents</h2>
				<button
					class="rounded px-2 py-1 text-sm text-slate-400 hover:bg-slate-800 hover:text-white focus-visible:outline-2 focus-visible:outline-teal-400"
					onclick={closeContents}
					aria-label="Close contents"
				>
					Esc ✕
				</button>
			</div>
			<div class="border-b border-slate-800 p-3">
				<input
					bind:this={searchInput}
					bind:value={query}
					type="search"
					placeholder="Search steps, or type a step number"
					aria-label="Search steps"
					class="w-full rounded-md border border-slate-700 bg-slate-950 px-3 py-2 text-sm text-slate-100 placeholder:text-slate-500 focus:border-teal-400 focus:ring-1 focus:ring-teal-400 focus:outline-none"
				/>
			</div>
			<div class="min-h-0 flex-1 overflow-y-auto px-2 py-3">
				{#each sections as section (section.name + section.entries[0].id)}
					<div class="mb-3">
						<p class="px-2 pb-1 text-xs font-semibold tracking-wider text-slate-500 uppercase">{section.name}</p>
						<ul>
							{#each section.entries as entry (entry.id)}
								<li>
									<a
										href={`/step/${entry.id}`}
										onclick={closeContents}
										aria-current={entry.id === step.id ? 'step' : undefined}
										class="flex items-center gap-2 rounded-md px-2 py-1.5 text-sm focus-visible:outline-2 focus-visible:outline-teal-400 {entry.id === step.id
											? 'bg-teal-500/15 font-semibold text-teal-200'
											: 'text-slate-300 hover:bg-slate-800 hover:text-white'}"
									>
										<span class="w-6 shrink-0 text-right text-xs text-slate-500 tabular-nums">{entry.id}</span>
										<span class="flex-1">{entry.label}</span>
										{#if visited.includes(entry.id)}
											<span class="text-xs text-teal-400" title="Visited" aria-label="visited">✓</span>
										{/if}
									</a>
								</li>
							{/each}
						</ul>
					</div>
				{:else}
					<p class="px-2 text-sm text-slate-500">No step matches “{query}”.</p>
				{/each}
			</div>
		</nav>
		<button class="flex-1 cursor-default bg-black/60" onclick={closeContents} aria-label="Close contents" tabindex="-1"></button>
	</div>
{/if}

<TutorialLayout>
	<svelte:fragment slot="header">
		<header class="border-b border-slate-800 bg-slate-900">
			<div class="flex items-center gap-3 px-4 py-2.5">
				<button
					class="flex items-center gap-2 rounded-md border border-slate-700 px-3 py-1.5 text-sm text-slate-200 hover:border-teal-400 hover:text-teal-200 focus-visible:outline-2 focus-visible:outline-teal-400"
					onclick={openContents}
					aria-haspopup="dialog"
					title="Open contents (Ctrl+K)"
				>
					<span aria-hidden="true">☰</span> Contents
				</button>
				<a href="/step/1" class="flex items-center gap-2 text-sm font-bold tracking-[0.14em] text-teal-300 uppercase">
					<svg class="h-7 w-7 shrink-0 text-teal-300" xmlns="http://www.w3.org/2000/svg" viewBox="0 0 64 64" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true">
					  <line x1="21" y1="10" x2="45" y2="34"/>
					  <line x1="19" y1="20" x2="25" y2="26"/>
					  <line x1="14" y1="24" x2="44" y2="54"/>
					  <line x1="30" y1="28" x2="50" y2="48"/>
					  <line x1="12" y1="34" x2="26" y2="48"/>
					  <line x1="36" y1="46" x2="40" y2="50"/>
					  <circle cx="13" cy="13" r="3"/>
					  <circle cx="49" cy="25" r="3"/>
					  <circle cx="10" cy="45" r="3"/>
					  <circle cx="39" cy="59" r="3"/>
					  <polygon points="40.1,8.4 40.2,12.5 44.0,14.2 40.0,15.6 39.7,19.8 37.1,16.4 33.0,17.4 35.4,13.9 33.3,10.3 37.3,11.5"/>
					  <polygon points="19.0,48.1 21.1,51.7 25.3,51.2 22.6,54.4 24.3,58.2 20.5,56.6 17.4,59.4 17.7,55.2 14.1,53.2 18.1,52.2"/>
					</svg>
					<span>Stratos <span class="font-normal text-slate-300">Tutorial</span></span></a>
				<p class="hidden min-w-0 flex-1 truncate text-sm text-slate-400 sm:block">
					{currentSection}{#if step.title !== currentSection}<span class="text-slate-600"> / </span>{step.title.slice(currentSection.length + 3)}{/if}
				</p>
				<a
					href={docsUrl}
					class="ml-auto text-xs font-medium tracking-[0.08em] text-slate-300 uppercase underline-offset-4 hover:text-white hover:underline focus-visible:outline-2 focus-visible:outline-teal-400"
				>
					Documentation
				</a>
				<button
					class="rounded-md border border-slate-700 px-2.5 py-1.5 text-xs tracking-[0.08em] text-slate-200 uppercase hover:border-teal-400 hover:text-teal-200 focus-visible:outline-2 focus-visible:outline-teal-400"
					onclick={toggleTheme}
					title="Switch between light and dark"
					aria-label={theme === 'dark' ? 'Switch to light theme' : 'Switch to dark theme'}
				>
					{theme === 'dark' ? '☀ Light' : '☾ Dark'}
				</button>
				<label class="flex items-center gap-2 text-sm text-slate-400">
					<span class="hidden md:inline">Jump to</span>
					<select
						class="max-w-[14rem] rounded-md border border-slate-700 bg-slate-950 px-2 py-1.5 text-sm text-slate-100 focus:border-teal-400 focus:outline-none"
						aria-label="Jump to step"
						value={step.id}
						onchange={(e) => goto(`/step/${e.currentTarget.value}`)}
					>
						{#each steps as s (s.id)}
							<option value={s.id}>{s.id}. {s.title}</option>
						{/each}
					</select>
				</label>
			</div>
			<div class="h-1 bg-slate-800" role="progressbar" aria-valuemin="0" aria-valuemax="100" aria-valuenow={progress} aria-label="Tutorial progress">
				<div class="h-1 bg-teal-400 transition-all" style={`width: ${progress}%`}></div>
			</div>
		</header>
	</svelte:fragment>

	<svelte:fragment slot="guide-content">
		<p class="mb-1 text-xs font-semibold tracking-wider text-teal-400 uppercase">Step {step.id} of {totalSteps}</p>
		<h1 class="mb-4 text-2xl font-bold text-white">{step.title}</h1>
		<!-- Step content is trusted HTML from tutorial-steps.ts -->
		{@html step.content}
	</svelte:fragment>

	<svelte:fragment slot="guide-navigation">
		<div class="flex items-center justify-between">
			<button
				class="rounded-md border border-slate-700 px-3 py-1.5 text-sm text-slate-200 hover:border-teal-400 hover:text-teal-200 focus-visible:outline-2 focus-visible:outline-teal-400 disabled:cursor-not-allowed disabled:opacity-40"
				onclick={goPrev}
				disabled={step.id === 1}
			>
				&larr; Previous
			</button>
			<span class="text-sm text-slate-400 tabular-nums">{step.id} / {totalSteps}</span>
			<button
				class="rounded-md bg-teal-600 px-3 py-1.5 text-sm font-semibold text-slate-950 hover:bg-white focus-visible:outline-2 focus-visible:outline-teal-300 disabled:cursor-not-allowed disabled:opacity-40"
				onclick={goNext}
				disabled={step.id === totalSteps}
			>
				Next &rarr;
			</button>
		</div>
	</svelte:fragment>

	<svelte:fragment slot="editor">
		<div class="flex h-full flex-col">
			<div class="relative flex-grow overflow-hidden rounded-lg border border-slate-800">
				<!-- Key block forces editor re-creation when step ID changes to reset content properly -->
				{#key step.id}
					<MonacoEditor bind:value={code} />
				{/key}
			</div>
			<div class="mt-3 flex items-center gap-3">
				<button
					class="rounded-md bg-teal-600 px-4 py-2 font-semibold text-slate-950 hover:bg-white focus-visible:outline-2 focus-visible:outline-teal-300 disabled:cursor-not-allowed disabled:opacity-50"
					onclick={runCode}
					disabled={isLoading}
				>
					{isLoading ? 'Running…' : '▶ Run code'}
				</button>
				<button
					class="rounded-md border border-slate-700 px-3 py-2 text-sm text-slate-300 hover:border-teal-400 hover:text-teal-200 focus-visible:outline-2 focus-visible:outline-teal-400"
					onclick={() => (code = step.initialCode)}
					title="Restore this step's starting code"
				>
					Reset
				</button>
				<span class="ml-auto hidden text-xs text-slate-500 sm:inline">Ctrl+Enter to run</span>
			</div>
		</div>
	</svelte:fragment>

	<svelte:fragment slot="preview">
		{#if isLoading}
			<p class="text-teal-300">Running…</p>
		{:else if output || error}
			{#if output}
				<pre class="mb-2 whitespace-pre-wrap text-slate-100">{output}</pre>
			{/if}
			{#if error}
				<!-- stderr of a run that succeeded is log output, not a failure -->
				<pre class="mb-2 whitespace-pre-wrap {exitCode === 0 ? 'text-slate-400' : 'text-red-400'}">{error}</pre>
			{/if}
			<p class="text-xs {exitCode === 0 ? 'text-teal-400' : 'text-red-400'}">
				{exitCode === 0 ? '✓ Finished' : `✗ Exit code ${exitCode}`}
			</p>
		{:else}
			<p class="text-slate-500">Run the code to see its output here.</p>
		{/if}
	</svelte:fragment>
</TutorialLayout>
