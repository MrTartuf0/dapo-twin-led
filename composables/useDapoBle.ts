/**
 * Bluetooth connection to the real dapo (firmware/DapoIMU).
 * Data format and update protocol: docs/data-protocol.md.
 *
 * The state lives at module level: the connection stays open when moving from the simulator
 * to the Firmware page and back.
 */

export const DAPO_SVC = 'a7f3c100-5d2e-4f8b-9e61-3c0d7b2a9e10'
export const DAPO_DATA = 'a7f3c101-5d2e-4f8b-9e61-3c0d7b2a9e10'
export const DAPO_CMD = 'a7f3c102-5d2e-4f8b-9e61-3c0d7b2a9e10'
export const DAPO_INFO = 'a7f3c103-5d2e-4f8b-9e61-3c0d7b2a9e10'
export const OTA_SVC = 'a7f3c110-5d2e-4f8b-9e61-3c0d7b2a9e10'
export const OTA_CTRL = 'a7f3c111-5d2e-4f8b-9e61-3c0d7b2a9e10'
export const OTA_DATA = 'a7f3c112-5d2e-4f8b-9e61-3c0d7b2a9e10'

/** one IMU sample: quaternion (board → world, Z up), acceleration in g, gyroscope in °/s */
export interface ImuSample { q: [number, number, number, number]; a: [number, number, number]; g: [number, number, number]; t: number }
export interface BoardInfo { fw: string; ota: number; board?: string }
export type OtaPhase = 'prepare' | 'erase' | 'send' | 'verify' | 'reboot' | 'done'
export interface OtaProgress { phase: OtaPhase; sent: number; total: number; kbps: number }

const connected = ref(false)
const connecting = ref(false)
const deviceName = ref('')
const info = ref<BoardInfo | null>(null)
const hz = ref(0)
const lastError = ref('')
const otaBusy = ref(false)

let device: any = null
let server: any = null
let cmdChar: any = null
const listeners = new Set<(s: ImuSample) => void>()
let count = 0
let hzTimer: ReturnType<typeof setInterval> | null = null

export const bleSupported = () => typeof navigator !== 'undefined' && 'bluetooth' in navigator

function onData(e: any) {
  const dv: DataView = e.target.value
  if (dv.byteLength < 20) return
  const v = (i: number) => dv.getInt16(2 * i, true)
  const s: ImuSample = {
    q: [v(0) / 32767, v(1) / 32767, v(2) / 32767, v(3) / 32767],
    a: [v(4) / 1000, v(5) / 1000, v(6) / 1000],
    g: [v(7) / 10, v(8) / 10, v(9) / 10],
    t: performance.now()
  }
  count++
  for (const l of listeners) l(s)
}

function onDisconnected() {
  connected.value = false
  server = null; cmdChar = null
  if (hzTimer) { clearInterval(hzTimer); hzTimer = null }
  hz.value = 0
}

/**
 * Text to show when connecting fails ('' when the user just closed the device chooser).
 * Browsers report a disabled Web Bluetooth or a switched-off adapter with the same
 * NotFoundError as a cancelled chooser, so the message tells them apart.
 */
export function bleErrorMessage(err: any): string {
  const msg = String(err?.message || err || '')
  if (err?.name === 'NotFoundError' && /cancel/i.test(msg)) return ''
  if (/adapter/i.test(msg)) return 'Bluetooth is off or missing on this computer: turn it on and try again.'
  if (/globally disabled/i.test(msg) || (err?.name === 'NotFoundError' && (navigator as any).brave)) {
    return 'Bluetooth is turned off in this browser. In Brave: open brave://flags, set "Web Bluetooth API" to Enabled and relaunch. Or use Chrome or Edge.'
  }
  return msg
}

async function connect() {
  lastError.value = ''
  if (!bleSupported()) { lastError.value = 'This browser has no Web Bluetooth: use Chrome or Edge (computer or Android).'; return false }
  connecting.value = true
  try {
    device = await (navigator as any).bluetooth.requestDevice({
      filters: [{ namePrefix: 'Dapo' }, { services: [DAPO_SVC] }],
      optionalServices: [DAPO_SVC, OTA_SVC]
    })
    device.addEventListener('gattserverdisconnected', onDisconnected)
    await openGatt()
    return true
  } catch (err: any) {
    lastError.value = bleErrorMessage(err)
    return false
  } finally {
    connecting.value = false
  }
}

/** (re)opens the connection to the device already chosen: also needed after an update */
async function openGatt() {
  server = await device.gatt.connect()
  deviceName.value = device.name || 'DapoIMU'
  const svc = await server.getPrimaryService(DAPO_SVC)
  cmdChar = await svc.getCharacteristic(DAPO_CMD)
  info.value = null
  try {
    const raw = await (await svc.getCharacteristic(DAPO_INFO)).readValue()
    info.value = JSON.parse(new TextDecoder().decode(raw))
  } catch { /* firmware older than the version with "info" */ }
  const data = await svc.getCharacteristic(DAPO_DATA)
  data.addEventListener('characteristicvaluechanged', onData)
  await data.startNotifications()
  connected.value = true
  count = 0
  if (hzTimer) clearInterval(hzTimer)
  hzTimer = setInterval(() => { hz.value = count; count = 0 }, 1000)
}

async function reconnect(tries = 8) {
  if (!device) return false
  for (let i = 0; i < tries; i++) {
    try { await openGatt(); return true } catch { await new Promise(r => setTimeout(r, 1500)) }
  }
  return false
}

function disconnect() {
  try { if (device?.gatt?.connected) device.gatt.disconnect() } catch { /* already closed */ }
  onDisconnected()
}

/** firmware commands: 'c' calibrates the gyroscope, 'r' levels, 'u' bootloader OTA mode */
async function sendCommand(c: string) {
  if (!cmdChar) throw new Error('Board not connected')
  const b = new Uint8Array([c.charCodeAt(0)])
  if (cmdChar.writeValueWithoutResponse) await cmdChar.writeValueWithoutResponse(b)
  else await cmdChar.writeValue(b)
}

function onSample(fn: (s: ImuSample) => void) {
  listeners.add(fn)
  return () => listeners.delete(fn)
}

/* ---------------- firmware update (our own OTA service) ---------------- */

export function crc32(bytes: Uint8Array) {
  let c = 0xFFFFFFFF
  for (let i = 0; i < bytes.length; i++) {
    c ^= bytes[i]
    for (let k = 0; k < 8; k++) c = (c >>> 1) ^ (0xEDB88320 & -(c & 1))
  }
  return (c ^ 0xFFFFFFFF) >>> 0
}

const OTA_ERRORS: Record<number, string> = {
  1: 'the firmware is too large for the Bluetooth update',
  2: 'the board was not ready for this step',
  3: 'CRC check failed',
  4: 'flash erase error'
}

async function updateFirmware(image: Uint8Array, onProgress: (p: OtaProgress) => void) {
  if (!server?.connected) throw new Error('Board not connected')
  if (info.value && image.length > info.value.ota) throw new Error(`The firmware is ${image.length} bytes: the board accepts at most ${info.value.ota}`)
  otaBusy.value = true
  const svc = await server.getPrimaryService(OTA_SVC).catch(() => {
    throw new Error('This firmware doesn\'t have the Bluetooth update yet: the first time, update over USB (.uf2 file).')
  })
  const ctrl = await svc.getCharacteristic(OTA_CTRL)
  const data = await svc.getCharacteristic(OTA_DATA)

  const notes: Uint8Array[] = []
  let wake: (() => void) | null = null
  const onNote = (e: any) => {
    const dv: DataView = e.target.value
    notes.push(new Uint8Array(dv.buffer, dv.byteOffset, dv.byteLength).slice())
    wake?.()
  }
  ctrl.addEventListener('characteristicvaluechanged', onNote)
  await ctrl.startNotifications()

  const u32 = (b: Uint8Array, at: number) => (b[at] | b[at + 1] << 8 | b[at + 2] << 16 | b[at + 3] << 24) >>> 0
  const op = (c: string) => c.charCodeAt(0)
  /** waits for a notification with the given code; an 'E' error stops everything */
  async function expect(code: string, timeoutMs: number) {
    const until = performance.now() + timeoutMs
    for (;;) {
      const i = notes.findIndex(n => n[0] === op(code) || n[0] === op('E'))
      if (i >= 0) {
        const n = notes.splice(0, i + 1)[i]
        if (n[0] === op('E')) throw new Error('The board rejected the update: ' + (OTA_ERRORS[n[1]] ?? `code ${n[1]}`))
        return n
      }
      const left = until - performance.now()
      if (left <= 0) throw new Error('The board is not responding (too far away or switched off?)')
      await new Promise<void>(r => { wake = r; setTimeout(r, Math.min(left, 250)) })
      wake = null
    }
  }
  const write = (b: number[] | Uint8Array) => ctrl.writeValueWithResponse
    ? ctrl.writeValueWithResponse(new Uint8Array(b))
    : ctrl.writeValue(new Uint8Array(b))

  try {
    const size = image.length
    const pad = (size + 15) & ~15
    const padded = new Uint8Array(pad).fill(0xFF); padded.set(image)
    const crc = crc32(image)
    const le = (v: number) => [v & 255, (v >>> 8) & 255, (v >>> 16) & 255, (v >>> 24) & 255]
    const t0 = performance.now()
    const report = (phase: OtaPhase, sent: number) =>
      onProgress({ phase, sent, total: pad, kbps: sent / 1024 / Math.max(0.001, (performance.now() - t0) / 1000) })

    report('erase', 0)
    await write([op('B'), ...le(size), ...le(crc)])
    let off = u32(await expect('K', 60000), 1)

    const WINDOW = 32
    while (off < pad) {
      for (let i = 0; i < WINDOW && off + 16 * i < pad; i++) {
        const o = off + 16 * i
        const pkt = new Uint8Array(20)
        pkt.set(le(o)); pkt.set(padded.subarray(o, o + 16), 4)
        await data.writeValueWithoutResponse(pkt)
      }
      await write([op('Q')])
      off = u32(await expect('K', 8000), 1)
      report('send', off)
    }

    report('verify', pad)
    await write([op('V')])
    const v = await expect('V', 15000)
    if (v[1] !== 1) throw new Error('The firmware received does not match (CRC): nothing was changed, try again')

    report('reboot', pad)
    await write([op('A')])
    await expect('A', 5000)
    // the board copies the firmware and reboots: the connection drops by itself
    await new Promise(r => setTimeout(r, 4000))
    const ok = await reconnect()
    report('done', pad)
    return ok
  } finally {
    ctrl.removeEventListener('characteristicvaluechanged', onNote)
    otaBusy.value = false
  }
}

export function useDapoBle() {
  return {
    connected: readonly(connected), connecting: readonly(connecting), deviceName: readonly(deviceName),
    info: readonly(info), hz: readonly(hz), lastError, otaBusy: readonly(otaBusy),
    connect, disconnect, reconnect, sendCommand, onSample, updateFirmware, supported: bleSupported
  }
}
