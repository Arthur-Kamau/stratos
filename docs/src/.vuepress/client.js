import { defineClientConfig } from 'vuepress/client'

// The docs show the installer as `curl -sSL https://get.stratos-lang.org | sh`. That host is
// a placeholder; the installer is served by this site at /install.sh (copied from
// scripts/install.sh when the site starts or builds). Rewrite the command on the page to use
// whatever host the reader is on, so the command they copy works: http://localhost:8001 in
// development, the real domain once deployed.
const PLACEHOLDER = /https?:\/\/get\.stratos-lang\.org(\/install\.sh)?/g

function useSiteInstallUrl() {
  if (typeof document === 'undefined') return
  const installUrl = `${window.location.origin}/install.sh`
  const walker = document.createTreeWalker(document.body, NodeFilter.SHOW_TEXT)
  const nodes = []
  while (walker.nextNode()) {
    if (walker.currentNode.nodeValue.includes('get.stratos-lang.org')) nodes.push(walker.currentNode)
  }
  for (const node of nodes) node.nodeValue = node.nodeValue.replace(PLACEHOLDER, installUrl)
}

export default defineClientConfig({
  enhance({ router }) {
    if (typeof window === 'undefined') return
    // after each navigation, once the new page has rendered
    router.afterEach(() => setTimeout(useSiteInstallUrl, 0))
  },
  setup() {
    if (typeof window === 'undefined') return
    window.addEventListener('load', useSiteInstallUrl)
    // the first page may render after `load` in development
    setTimeout(useSiteInstallUrl, 300)
  },
})
