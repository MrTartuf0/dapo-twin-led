export default defineNuxtConfig({
  ssr: false,
  compatibilityDate: '2025-01-01',
  app: {
    head: {
      title: 'Dapo Twin',
      htmlAttrs: { lang: 'en' },
      meta: [{ name: 'viewport', content: 'width=device-width, initial-scale=1' }]
    }
  },
  css: ['~/assets/main.css'],
  // pages generated as static files (Netlify): the simulator and the Firmware page
  nitro: { prerender: { routes: ['/', '/firmware'] } }
})
