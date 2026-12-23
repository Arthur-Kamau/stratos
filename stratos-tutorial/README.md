# sv

Everything you need to build a Svelte project, powered by [`sv`](https://github.com/sveltejs/cli).

## Creating a project

If you're seeing this, you've probably already done this step. Congrats!

```sh
# create a new project in the current directory
npx sv create

# create a new project in my-app
npx sv create my-app
```

## Developing

Once you've created a project and installed dependencies with `npm install` (or `pnpm install` or `yarn`), start a development server:

```sh
npm run dev

# or start the server and open the app in a new browser tab
npm run dev -- --open
```

## Building

To create a production version of your app:

```sh
npm run build
```

You can preview the production build with `npm run preview`.

> To deploy your app, you may need to install an [adapter](https://svelte.dev/docs/kit/adapters) for your target environment.

## Running visitors' code safely

Anyone who can reach the tutorial can submit any program, so each run is limited
(`src/lib/server/runner.ts`, `src/routes/api/run/+server.ts`):

| Limit | Default | Setting |
|---|---|---|
| Run time | 5 seconds, then killed | |
| Output | 256 KB, then killed | |
| Program size | 64 KB | |
| Runs at once | 1 per visitor, 4 overall | |
| Runs per address | 30 a minute | `TUTORIAL_RUNS_PER_MINUTE` |
| Memory (Linux, needs `prlimit`) | 1024 MB | `TUTORIAL_MEMORY_LIMIT_MB` |
| Unused projects | removed after 24 hours | `TUTORIAL_PROJECT_TTL_HOURS` |
| Sandbox (Linux, needs `bwrap`) | used when it works | `TUTORIAL_SANDBOX` = `auto`, `require`, `off` |

Inside the sandbox a program has no network, cannot see `/home`, `/root`, `/tmp` or other
visitors' projects, and can write only to its own project. The server logs which limits are
active when it starts (`[tutorial] code runs: sandbox=...`).

**On a public server set `TUTORIAL_SANDBOX=require`**, so that code is refused, not run
unprotected, if bubblewrap is missing. Behind a reverse proxy, also set SvelteKit's
`ADDRESS_HEADER` (for example `X-Forwarded-For`), or every visitor shares one rate limit.
