import { viteBundler } from '@vuepress/bundler-vite'
import { defaultTheme } from '@vuepress/theme-default'
import { defineUserConfig } from 'vuepress'

// The interactive tutorial is a separate app (stratos-tutorial/). Set STRATOS_TUTORIAL_URL to
// its public address when building for deployment; the default is its local dev server.
const tutorialUrl = process.env.STRATOS_TUTORIAL_URL ?? 'http://localhost:5173/'

export default defineUserConfig({
  lang: 'en-US',
  title: 'Stratos',
  description: 'Modern, safe, and expressive programming language with powerful type system and native async support',

  head: [
    ['link', { rel: 'icon', type: 'image/svg+xml', href: '/images/logo.svg' }],
    ['meta', { name: 'theme-color', content: '#f5f5f5' }],
  ],

  bundler: viteBundler(),

  theme: defaultTheme({
    logo: '/images/logo.svg',
    logoDark: '/images/logo-dark.svg',

    navbar: [
      {
        text: 'Tutorial',
        link: tutorialUrl,
      },
      {
        text: 'Guide',
        link: '/guide/',
      },
    
      {
        text: 'Reference',
        children: [
          {
            text: 'CLI Reference',
            link: '/reference/cli',
          },
          {
            text: 'Standard Library',
            link: '/reference/stdlib',
          },
        ],
      },
      {
        text: 'API',
        link: '/stdlib/',
      },
      {
        text: 'Community',
        link: '/community/',
      },
     
    ],

    sidebar: {
      '/guide/': [
        {
          text: 'Introduction',
          children: [
            '/guide/README.md',
            '/guide/getting-started.md',
            '/guide/installation.md',
          ],
        },
        {
          text: 'Language Features',
          children: [
            '/guide/basics.md',
            '/guide/control-flow.md',
            '/guide/functions.md',
            '/guide/null-safety.md',
            '/guide/oop.md',
            '/guide/packages.md',
          ],
        },
        {
          text: 'Advanced Topics',
          children: [
            '/guide/advanced-features.md',
            '/guide/concurrency.md',
            '/guide/async.md',
            '/guide/error-handling.md',
            '/guide/strings.md',
            '/guide/testing.md',
            '/guide/memory-management.md',
            '/guide/dependency-management.md',
          ],
        },
      ],
      '/reference/': [
        {
          text: 'Reference',
          children: [
            '/reference/cli.md',
            '/reference/stdlib.md',
          ],
        },
      ],
      '/stdlib/': [
        {
          text: 'Standard Library API',
          children: [
            '/stdlib/README.md',
            '/stdlib/async.md',
            '/stdlib/base64.md',
            '/stdlib/collections.md',
            '/stdlib/concurrent.md',
            '/stdlib/convert.md',
            '/stdlib/crypto.md',
            '/stdlib/csv.md',
            '/stdlib/db.md',
            '/stdlib/ffi.md',
            '/stdlib/fs.md',
            '/stdlib/greeting.md',
            '/stdlib/gui.md',
            '/stdlib/http.md',
            '/stdlib/io.md',
            '/stdlib/json.md',
            '/stdlib/log.md',
            '/stdlib/maps.md',
            '/stdlib/math.md',
            '/stdlib/mysql.md',
            '/stdlib/net.md',
            '/stdlib/os.md',
            '/stdlib/psql.md',
            '/stdlib/redis.md',
            '/stdlib/regex.md',
            '/stdlib/strings.md',
            '/stdlib/template.md',
            '/stdlib/terminal.md',
            '/stdlib/testing.md',
            '/stdlib/time.md',
            '/stdlib/websocket.md',
            '/stdlib/xml.md',
            '/stdlib/yaml.md',
            '/stdlib/zip.md',
          ],
        },
      ],
      '/community/': [
        {
          text: 'Community',
          children: [
            '/community/README.md',
            '/community/contributing.md',
            '/community/help.md',
            '/community/license.md',
          ],
        },
      ],
    },

    repo: 'Arthur-Kamau/stratos',
    docsBranch: 'master',
    docsDir: 'docs/src',
    editLink: true,
    editLinkText: 'Edit this page on GitHub',
    lastUpdated: true,
    contributors: true,
  }),
})