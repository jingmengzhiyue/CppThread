import { defineShikiSetup } from '@slidev/types'

export default defineShikiSetup(() => ({
  themes: {
    light: 'github-dark-high-contrast',
    dark: 'github-dark-high-contrast',
  },
  colorReplacements: {
    '#ff9492': '#7dd3fc',
    '#ffb757': '#5eead4',
    '#bdc4cc': '#718096',
    '#ffb1af': '#fb7185',
  },
}))

