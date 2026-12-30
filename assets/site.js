for (const group of document.querySelectorAll('[data-tabs]')) {
  const list = group.querySelector('[data-tablist]')
  const tabs = [...group.querySelectorAll('[data-tab]')]
  const panels = tabs.map(tab => document.getElementById(tab.getAttribute('aria-controls')))
  if (!list || !tabs.length || panels.some(panel => !group.contains(panel))) continue

  function select(index) {
    tabs.forEach((tab, i) => {
      tab.tabIndex = i === index ? 0 : -1
      tab.setAttribute('aria-selected', String(i === index))
      panels[i].hidden = i !== index
    })
  }

  list.setAttribute('role', 'tablist')
  tabs.forEach((tab, i) => {
    tab.setAttribute('role', 'tab')
    panels[i].setAttribute('role', 'tabpanel')
    panels[i].setAttribute('aria-labelledby', tab.id)
    panels[i].tabIndex = 0
    tab.addEventListener('click', () => select(i))
    tab.addEventListener('keydown', event => {
      if (event.altKey || event.ctrlKey || event.metaKey || event.shiftKey) return
      let next
      switch (event.key) {
        case 'Home': next = 0; break
        case 'End': next = tabs.length - 1; break
        case 'ArrowLeft': next = (i + tabs.length - 1) % tabs.length; break
        case 'ArrowRight': next = (i + 1) % tabs.length; break
        default: return
      }
      event.preventDefault()
      select(next)
      tabs[next].focus()
    })
  })
  select(0)
  list.hidden = false
}

for (const panel of document.querySelectorAll('[data-panel]')) {
  const button = panel.querySelector('[data-copy]')
  const code = panel.querySelector('pre > code')
  const label = button?.querySelector('[data-label]')
  if (!label || !code) continue

  let reset
  let latest = 0
  button.addEventListener('click', async () => {
    const request = ++latest
    clearTimeout(reset)
    label.textContent = button.dataset.idle
    try {
      await navigator.clipboard.writeText(code.textContent)
      if (request !== latest) return
      label.textContent = button.dataset.done
    } catch {
      if (request !== latest) return
      if (!panel.hidden) window.getSelection()?.selectAllChildren(code)
      label.textContent = button.dataset.error
    }
    reset = setTimeout(() => { label.textContent = button.dataset.idle }, 2000)
  })
  button.hidden = false
}

for (const boot of document.querySelectorAll('[data-boot]')) {
  const button = boot.querySelector('[data-replay]')
  const stages = boot.querySelectorAll('[data-stage]')
  if (!button || !stages.length || !window.matchMedia) continue

  const reduced = window.matchMedia('(prefers-reduced-motion: reduce)')
  let timer
  function stop() {
    clearTimeout(timer)
    boot.classList.remove('is-replaying')
    stages.forEach(stage => stage.classList.remove('is-active'))
  }
  function play(i) {
    if (i === stages.length) return stop()
    stages[i - 1]?.classList.remove('is-active')
    stages[i].classList.add('is-active')
    timer = setTimeout(() => play(i + 1), 480)
  }
  function updateMotion() {
    stop()
    button.hidden = reduced.matches
  }
  button.addEventListener('click', () => {
    if (reduced.matches) return
    stop()
    boot.classList.add('is-replaying')
    play(0)
  })
  reduced.addEventListener('change', updateMotion)
  updateMotion()
}
