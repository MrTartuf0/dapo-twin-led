<script setup lang="ts">
/**
 * Updating the dapo's firmware: from the browser over Bluetooth (the firmware's OTA service),
 * from a phone with the bootloader's OTA mode, or over USB with the .uf2 file.
 */
import type { OtaProgress } from '~/composables/useDapoBle'

useHead({ title: 'Firmware · Dapo Twin' })

const REPO = 'https://github.com/MrTartuf0/dapo-twin-led'
const ble = useDapoBle()

interface SiteFirmware { version: string; file: string; size: number; crc32: number; sha256: string }
const site = ref<SiteFirmware | null>(null)
const progress = ref<OtaProgress | null>(null)
const message = ref('')
const error = ref('')
const picked = ref<{ name: string; bytes: Uint8Array } | null>(null)

onMounted(async () => {
  try {
    const r = await fetch('/firmware/latest.json', { cache: 'no-store' })
    if (r.ok) site.value = await r.json()
  } catch { /* in local development there is no firmware: the CI adds it */ }
})

const fileBase = computed(() => site.value?.file.replace(/\.bin$/, '') ?? '')
const upToDate = computed(() => !!site.value && ble.info.value?.fw === site.value.version)
const busy = computed(() => ble.otaBusy.value)
const percent = computed(() => progress.value ? Math.round(100 * progress.value.sent / Math.max(1, progress.value.total)) : 0)
const PHASES: Record<string, string> = {
  prepare: 'Preparing', erase: 'Erasing the update area (about 10 s)', send: 'Sending the firmware',
  verify: 'Checking the CRC on the board', reboot: 'The board installs it and reboots', done: 'Done'
}

async function run(bytes: Uint8Array, label: string) {
  error.value = ''; message.value = ''
  progress.value = { phase: 'prepare', sent: 0, total: bytes.length, kbps: 0 }
  try {
    const back = await ble.updateFirmware(bytes, p => { progress.value = p })
    message.value = back
      ? `Updated to ${ble.info.value?.fw ?? label}.`
      : `Firmware ${label} installed. Reconnect the board to check the version.`
  } catch (e: any) {
    error.value = e?.message || String(e)
    progress.value = null
  }
}

async function updateFromSite() {
  if (!site.value) return
  error.value = ''
  const r = await fetch('/firmware/latest.bin', { cache: 'no-store' })
  const bytes = new Uint8Array(await r.arrayBuffer())
  if (bytes.length !== site.value.size || crc32(bytes) !== site.value.crc32) {
    error.value = 'The downloaded file does not match firmware.json: reload the page and try again.'
    return
  }
  await run(bytes, site.value.version)
}

async function onPick(e: Event) {
  const input = e.target as HTMLInputElement
  const f = input.files?.[0]
  input.value = ''
  if (!f) return
  if (!f.name.toLowerCase().endsWith('.bin')) { error.value = 'You need the .bin file (the .uf2 is for USB, the .zip for the phone).'; return }
  picked.value = { name: f.name, bytes: new Uint8Array(await f.arrayBuffer()) }
}

async function bootloaderOta() {
  error.value = ''
  if (!confirm('The board will reboot into the bootloader\'s update mode and stop sending data until you update it or switch it off and on again. Continue?')) return
  try {
    await ble.sendCommand('u')
    message.value = 'The board is in update mode: now use nRF Connect on your phone (steps below).'
  } catch (e: any) { error.value = e?.message || String(e) }
}

const kb = (b: number) => (b / 1024).toFixed(0) + ' KB'
</script>

<template>
  <main class="page">
    <header class="head">
      <AppNav />
      <h1>Dapo firmware</h1>
      <p class="muted">Three ways to update the XIAO nRF52840 Sense board: from the browser over Bluetooth, from a phone, or over USB (always possible, also for recovery).</p>
    </header>

    <section class="card">
      <h2>Your board</h2>
      <div v-if="!ble.supported()" class="warn">This browser has no Web Bluetooth: open the page with Chrome or Edge on a computer or Android. You can still update over USB (last section).</div>
      <div class="row">
        <button v-if="!ble.connected.value" class="primary" :disabled="ble.connecting.value || !ble.supported()" @click="ble.connect()">
          {{ ble.connecting.value ? 'Connecting…' : 'Connect over Bluetooth' }}
        </button>
        <button v-else :disabled="busy" @click="ble.disconnect()">Disconnect</button>
        <span v-if="ble.connected.value" class="ok">● {{ ble.deviceName.value }} · {{ ble.hz.value }} Hz</span>
      </div>
      <dl v-if="ble.connected.value" class="facts">
        <dt>Firmware on the board</dt><dd>{{ ble.info.value?.fw ?? 'a version older than the Bluetooth update' }}</dd>
        <dt>Space for the update</dt><dd>{{ ble.info.value ? kb(ble.info.value.ota) : '—' }}</dd>
      </dl>
      <p v-if="ble.lastError.value" class="error">{{ ble.lastError.value }}</p>
    </section>

    <section class="card">
      <h2>Update from the browser <span class="tag">experimental</span></h2>
      <p class="muted">The new firmware goes into a second area of the flash; the board checks its CRC and only then installs it. Keep the dapo close and the page open: it takes about a minute.</p>
      <div v-if="site" class="row">
        <button class="primary" :disabled="!ble.connected.value || busy" @click="updateFromSite">
          Install {{ site.version }} ({{ kb(site.size) }})
        </button>
        <span v-if="upToDate" class="ok">the board already has this version</span>
      </div>
      <p v-else class="muted">The CI publishes the latest firmware here together with the site. You can also pick a .bin file from the <a :href="REPO + '/releases'" target="_blank" rel="noopener">releases</a>.</p>
      <div class="row">
        <label class="filebtn">Choose a .bin file<input type="file" accept=".bin" @change="onPick"></label>
        <button v-if="picked" :disabled="!ble.connected.value || busy" @click="run(picked.bytes, picked.name)">Install {{ picked.name }} ({{ kb(picked.bytes.length) }})</button>
      </div>
      <div v-if="progress" class="progress">
        <div class="bar"><div :style="{ width: percent + '%' }" /></div>
        <span>{{ PHASES[progress.phase] }}<template v-if="progress.phase === 'send'"> · {{ percent }}% · {{ progress.kbps.toFixed(1) }} KB/s</template></span>
      </div>
      <p v-if="message" class="ok">{{ message }}</p>
      <p v-if="error" class="error">{{ error }}</p>
    </section>

    <section class="card">
      <h2>Update from a phone (bootloader)</h2>
      <p class="muted">The official route of the XIAO's Adafruit bootloader, with its own CRC check. It also works with firmware too large for the browser update.</p>
      <ol>
        <li>On your phone, install <b>nRF Connect for Mobile</b> (Nordic) or <b>Bluefruit Connect</b> (Adafruit).</li>
        <li>Download the <code>-dfu.zip</code> package to your phone:
          <a v-if="site" :href="`/firmware/${fileBase}-dfu.zip`" download>{{ fileBase }}-dfu.zip</a>
          <template v-else>from the <a :href="REPO + '/releases/latest'" target="_blank" rel="noopener">Releases</a> page</template>.
        </li>
        <li><button :disabled="!ble.connected.value || busy" @click="bootloaderOta">Restart the board in update mode</button> (this page then loses the connection).</li>
        <li>In the app, connect to the DFU device that appears, choose <i>DFU</i> and the .zip file.</li>
      </ol>
    </section>

    <section class="card">
      <h2>Over USB: first install and recovery</h2>
      <ol>
        <li>Connect the XIAO to the computer with the USB-C cable.</li>
        <li>Press the tiny reset button <b>twice in a row</b>: a drive called <code>XIAO-SENSE</code> appears.</li>
        <li>Drag onto the drive the file
          <a v-if="site" :href="`/firmware/${fileBase}.uf2`" download>{{ fileBase }}.uf2</a>
          <template v-else><code>.uf2</code> from the <a :href="REPO + '/releases/latest'" target="_blank" rel="noopener">Releases</a> page</template>.
          The drive disappears and the board restarts with the new firmware.
        </li>
      </ol>
      <p class="muted">This always works, even if a Bluetooth update stopped halfway.</p>
    </section>
  </main>
</template>

<style scoped>
.page { max-width: 820px; margin: 0 auto; padding: 1.5rem; display: flex; flex-direction: column; gap: 1rem; }
.head h1 { margin: 0.8rem 0 0.3rem; font-size: 1.5rem; }
.muted { color: var(--muted); font-size: 0.9rem; margin: 0; }
.card { background: var(--panel); border: 1px solid var(--border); border-radius: 12px; padding: 1rem 1.2rem; display: flex; flex-direction: column; gap: 0.7rem; }
.card h2 { margin: 0; font-size: 1.05rem; }
.tag { font-size: 0.7rem; color: var(--accent); border: 1px solid var(--accent); border-radius: 99px; padding: 0.05rem 0.45rem; vertical-align: middle; margin-left: 0.4rem; }
.row { display: flex; gap: 0.6rem; align-items: center; flex-wrap: wrap; }
.ok { color: var(--accent-2); font-size: 0.9rem; margin: 0; }
.error { color: #ff7b7b; font-size: 0.9rem; margin: 0; }
.warn { background: rgba(255, 179, 71, 0.1); border: 1px solid rgba(255, 179, 71, 0.4); border-radius: 8px; padding: 0.6rem 0.8rem; font-size: 0.9rem; }
.facts { display: grid; grid-template-columns: max-content 1fr; gap: 0.3rem 1rem; margin: 0; font-size: 0.9rem; }
.facts dt { color: var(--muted); }
.facts dd { margin: 0; font-variant-numeric: tabular-nums; }
.filebtn { border: 1px dashed var(--border); border-radius: 8px; padding: 0.5rem 0.9rem; cursor: pointer; font-size: 0.9rem; }
.filebtn:hover { border-color: var(--accent); }
.filebtn input { display: none; }
.progress { display: flex; flex-direction: column; gap: 0.35rem; font-size: 0.85rem; color: var(--muted); }
.bar { height: 8px; background: var(--bg); border: 1px solid var(--border); border-radius: 99px; overflow: hidden; }
.bar div { height: 100%; background: linear-gradient(90deg, var(--accent), var(--accent-2)); transition: width 0.2s; }
ol { margin: 0; padding-left: 1.2rem; display: flex; flex-direction: column; gap: 0.45rem; font-size: 0.92rem; }
a { color: var(--accent-2); }
code { background: var(--bg); padding: 0.05rem 0.35rem; border-radius: 4px; }
</style>
