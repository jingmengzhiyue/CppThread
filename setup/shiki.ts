import { defineShikiSetup } from '@slidev/types'

export default defineShikiSetup(() => ({
  themes: {
    light: 'github-dark-high-contrast',
    dark: 'github-dark-high-contrast',
  },
  colorReplacements: {
    '#ff9492': '#a9c7fe',  // keywords and operators
    '#ffb757': '#aad9d5',  // names
    '#bdc4cc': '#aab9c5',  // comments
    '#ffb1af': '#ff9588',  // invalid tokens
  },
}))

