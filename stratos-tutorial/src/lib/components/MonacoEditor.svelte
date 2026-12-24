<script lang="ts">
	import { onMount, onDestroy } from 'svelte';
	import type * as Monaco from 'monaco-editor/esm/vs/editor/editor.api';

	export let value: string;
	export let language = 'stratos';
	export let readOnly = false;

	let editorElement: HTMLDivElement;
	let editor: Monaco.editor.IStandaloneCodeEditor;
	let monaco: typeof Monaco;

	onMount(async () => {
		// Import monaco dynamically to avoid SSR issues
		monaco = await import('monaco-editor');

		// Define Stratos language
		monaco.languages.register({ id: 'stratos' });
		monaco.languages.setLanguageConfiguration('stratos', {
			comments: { lineComment: '//', blockComment: ['/*', '*/'] },
			brackets: [['{', '}'], ['[', ']'], ['(', ')']],
			autoClosingPairs: [
				{ open: '{', close: '}' },
				{ open: '[', close: ']' },
				{ open: '(', close: ')' },
				{ open: '"', close: '"', notIn: ['string', 'comment'] }
			],
			surroundingPairs: [
				{ open: '{', close: '}' },
				{ open: '[', close: ']' },
				{ open: '(', close: ')' },
				{ open: '"', close: '"' }
			]
		});
		// Keywords and operators follow src/src/lexer/Lexer.cpp. The second group of keywords
		// is contextual: the parser reads them as keywords only in certain positions.
		monaco.languages.setMonarchTokensProvider('stratos', {
			defaultToken: '',
			keywords: [
				'and', 'as', 'async', 'await', 'break', 'case', 'class', 'constructor', 'continue',
				'defer', 'else', 'enum', 'fn', 'for', 'if', 'interface', 'not', 'or', 'package',
				'pub', 'return', 'select', 'struct', 'super', 'this', 'type', 'use', 'val', 'var',
				'when', 'while',
				'catch', 'downTo', 'expect', 'finally', 'go', 'in', 'is', 'loop', 'override',
				'private', 'step', 'throw', 'try'
			],
			constants: ['true', 'false', 'None', 'Some', 'Ok', 'Err', 'null', 'nil'],
			typeKeywords: [
				'int', 'double', 'float', 'bool', 'string', 'char', 'void', 'unit', 'any',
				'i8', 'i16', 'i32', 'i64', 'u8', 'u16', 'u32', 'u64', 'f32', 'f64', 'usize', 'isize',
				'array', 'map'
			],
			operators: [
				'=', '==', '!=', '<', '>', '<=', '>=', '+', '-', '*', '/', '%',
				'+=', '-=', '*=', '/=', '%=', '++', '--', '!', '&&', '||',
				'&', '|', '^', '~', '<<', '>>', '->', '=>', '<-', '|>',
				'?', '?.', '?:', ':'
			],
			symbols: /[=><!~?:&|+\-*\/\^%]+/,
			escapes: /\\(?:[nrt0\\"'$]|u[0-9A-Fa-f]{4})/,
			tokenizer: {
				root: [
					// as? is one operator
					[/\bas\?/, 'keyword'],
					[/[a-z_][a-zA-Z0-9_]*/, {
						cases: {
							'@keywords': 'keyword',
							'@constants': 'constant',
							'@typeKeywords': 'type',
							'@default': 'identifier'
						}
					}],
					[/[A-Z][a-zA-Z0-9_]*/, {
						cases: { '@constants': 'constant', '@default': 'type.identifier' }
					}],

					{ include: '@whitespace' },

					// Ranges and spread before member access
					[/\.\.\.|\.\.=|\.\./, 'operator'],
					// A name after a dot is a member, even when it spells a keyword
					[/(\.)([a-zA-Z_][a-zA-Z0-9_]*)/, ['delimiter', 'identifier']],

					[/[{}()\[\]]/, '@brackets'],
					[/@symbols/, { cases: { '@operators': 'operator', '@default': '' } }],

					[/0[xX][0-9a-fA-F_]+/, 'number'],
					[/0[bB][01_]+/, 'number'],
					[/0[oO][0-7_]+/, 'number'],
					[/\d[\d_]*\.\d[\d_]*([eE][\-+]?\d+)?/, 'number'],
					[/\d[\d_]*/, 'number'],

					[/[;,.]/, 'delimiter'],

					[/"""/, 'string', '@tripleString'],
					[/"/, 'string', '@string'],
					[/'(?:[^'\\]|\\.)'/, 'string']
				],
				whitespace: [
					[/[ \t\r\n]+/, ''],
					[/\/\*/, 'comment', '@comment'],
					[/\/\/.*$/, 'comment']
				],
				comment: [
					[/[^\/*]+/, 'comment'],
					[/\*\//, 'comment', '@pop'],
					[/[\/*]/, 'comment']
				],
				string: [
					[/[^\\"$]+/, 'string'],
					[/@escapes/, 'string.escape'],
					[/\\./, 'string.escape'],
					[/\$\{/, 'delimiter.bracket', '@interpolation'],
					[/\$[a-zA-Z_][a-zA-Z0-9_]*/, 'identifier'],
					[/\$/, 'string'],
					[/"/, 'string', '@pop']
				],
				tripleString: [
					[/"""/, 'string', '@pop'],
					[/[^\\"$]+/, 'string'],
					[/@escapes/, 'string.escape'],
					[/\\./, 'string.escape'],
					[/\$\{/, 'delimiter.bracket', '@interpolation'],
					[/\$[a-zA-Z_][a-zA-Z0-9_]*/, 'identifier'],
					[/[$"]/, 'string']
				],
				// Code inside ${ ... }; braces nest
				interpolation: [
					[/\{/, 'delimiter.bracket', '@push'],
					[/\}/, 'delimiter.bracket', '@pop'],
					{ include: 'root' }
				]
			}
		} as Monaco.languages.IMonarchLanguage);

        // Define a simple dark theme
        // The page calls this when the reader switches theme ('vs' is Monaco's built-in light theme)
        (window as any).__stratosEditorTheme = (t: string) => monaco.editor.setTheme(t === 'light' ? 'vs' : 'stratos-dark');
        monaco.editor.defineTheme('stratos-dark', {
            base: 'vs-dark',
            inherit: true,
            rules: [
                { token: 'keyword', foreground: 'C586C0' },
                { token: 'constant', foreground: '569CD6' },
                { token: 'type', foreground: '4EC9B0' },
                { token: 'type.identifier', foreground: '4EC9B0' },
                { token: 'operator', foreground: 'D4D4D4' },
                { token: 'string.escape', foreground: 'D7BA7D' },
                { token: 'identifier', foreground: '9CDCFE' },
                { token: 'string', foreground: 'CE9178' },
                { token: 'number', foreground: 'B5CEA8' },
                { token: 'comment', foreground: '6A9955' },
            ],
            colors: {
                'editor.background': '#1e1e1e', // VS Code Dark+ editor background
                'editorCursor.foreground': '#f5f5f5',
                'editor.selectionBackground': '#264f78', // VS Code Dark+ selection
                'editor.lineHighlightBackground': '#2a2a2a',
                'editorLineNumber.activeForeground': '#f5f5f5'
            }
        });

		editor = monaco.editor.create(editorElement, {
			value,
			language,
            theme: document.documentElement.dataset.theme === 'light' ? 'vs' : 'stratos-dark',
			readOnly,
			minimap: { enabled: false },
			automaticLayout: true,
            fontSize: 14,
            fontFamily: 'ui-monospace, SFMono-Regular, Menlo, Monaco, Consolas, "Liberation Mono", "Courier New", monospace',
            scrollBeyondLastLine: false,
            padding: { top: 16, bottom: 16 }
		});

		editor.onDidChangeModelContent(() => {
			value = editor.getValue();
		});
	});

	onDestroy(() => {
		if (editor) {
			editor.dispose();
		}
	});

    // React to external value changes
    $: if (editor && value !== editor.getValue()) {
        editor.setValue(value);
    }
</script>

<div bind:this={editorElement} class="w-full h-full min-h-[400px]"></div>