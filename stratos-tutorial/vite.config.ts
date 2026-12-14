import { sveltekit } from '@sveltejs/kit/vite';
import { defineConfig } from 'vite';
import pkg from 'vite-plugin-monaco-editor';
const monacoEditorPlugin = pkg.default;

export default defineConfig({
	plugins: [sveltekit(), monacoEditorPlugin({})],
	server: {
		port: 8002,
		// Running code writes the reader's program under temp_projects/. Without this the dev
		// server sees a changed file and reloads the page, wiping the output.
		watch: { ignored: ['**/temp_projects/**'] }
	}
});
