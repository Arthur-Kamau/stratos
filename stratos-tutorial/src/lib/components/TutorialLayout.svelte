<script lang="ts">
	// Three panels (guide, editor, output) under an optional header.
	// Side by side on wide screens, stacked on narrow ones.
</script>

<div class="flex h-screen flex-col bg-slate-950 text-slate-100">
	<slot name="header" />

	<div class="flex min-h-0 flex-1 flex-col lg:flex-row">
		<!-- Guide Panel -->
		<section class="flex min-h-0 flex-1 flex-col border-b border-slate-800 p-4 lg:w-1/3 lg:flex-none lg:border-r lg:border-b-0" aria-label="Guide">
			<div class="guide-content min-h-0 flex-grow overflow-y-auto pr-2">
				<slot name="guide-content" />
			</div>
			<div class="mt-4 border-t border-slate-800 pt-4">
				<slot name="guide-navigation" />
			</div>
		</section>

		<!-- Editor Panel -->
		<section class="flex min-h-[18rem] flex-1 flex-col border-b border-slate-800 p-4 lg:w-1/3 lg:flex-none lg:border-r lg:border-b-0" aria-label="Code editor">
			<h2 class="mb-3 text-xs font-semibold tracking-wider text-slate-400 uppercase">Code editor</h2>
			<div class="editor-container min-h-0 flex-grow">
				<slot name="editor" />
			</div>
		</section>

		<!-- Output Panel -->
		<section class="flex min-h-[10rem] flex-1 flex-col p-4 lg:w-1/3 lg:flex-none" aria-label="Output">
			<h2 class="mb-3 text-xs font-semibold tracking-wider text-slate-400 uppercase">Output</h2>
			<div class="preview-container min-h-0 flex-grow overflow-y-auto rounded-lg border border-slate-800 bg-slate-900 p-3 font-mono text-sm" aria-live="polite">
				<slot name="preview" />
			</div>
		</section>
	</div>
</div>

<style>
	/* Step content is HTML from tutorial-steps.ts; give its links and code the teal accent. */
	.guide-content :global(a) {
		color: var(--color-teal-300);
		text-decoration: underline;
	}
	.guide-content :global(code) {
		border-radius: 0.3rem;
		background: color-mix(in srgb, var(--color-teal-400) 14%, transparent);
		padding: 0.1rem 0.35rem;
		color: var(--color-teal-200);
		font-size: 0.9em;
	}
	.guide-content :global(pre code) {
		background: none;
		padding: 0;
	}
	.guide-content :global(h3) {
		color: var(--color-teal-300);
	}
</style>
