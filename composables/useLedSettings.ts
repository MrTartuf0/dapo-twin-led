/** settings of the simulated LEDs, shared between the panel and the simulator */
import type { LedEffectName, LedLayoutName } from '~/utils/leds'

const on = ref(false)                        // off = like a dapo without LEDs
const layout = ref<LedLayoutName>('spokes')
const effect = ref<LedEffectName>('speed')
const diffuseCm = ref(2.5)                   // how far the light spreads in the fabric
const night = ref(false)                     // dark scene: the light shows better

export function useLedSettings() {
  return { on, layout, effect, diffuseCm, night }
}
