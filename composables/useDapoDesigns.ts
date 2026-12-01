export interface DapoDesign {
  id: string
  name: string
  front: string // PNG data URL (already rasterised)
  back: string
}

/** Resolution of the rasterised texture. 1024 is a good quality/size trade-off. */
export const RASTER_SIZE = 1024

export const DEFAULT_FRONT = '/designs/spider.png'
export const DEFAULT_BACK = '/designs/spider.png'

/* ---------- minimal IndexedDB (base64 PNGs exceed the localStorage limits) ---------- */
// the database keeps its original name so designs saved before the rename are not lost
const DB = 'dapo-spin'
const STORE = 'designs'

function openDb(): Promise<IDBDatabase> {
  return new Promise((resolve, reject) => {
    const req = indexedDB.open(DB, 1)
    req.onupgradeneeded = () => req.result.createObjectStore(STORE, { keyPath: 'id' })
    req.onsuccess = () => resolve(req.result)
    req.onerror = () => reject(req.error)
  })
}

async function dbAll(): Promise<DapoDesign[]> {
  const db = await openDb()
  return new Promise((resolve, reject) => {
    const req = db.transaction(STORE).objectStore(STORE).getAll()
    req.onsuccess = () => resolve(req.result)
    req.onerror = () => reject(req.error)
  })
}

async function dbPut(d: DapoDesign) {
  const db = await openDb()
  db.transaction(STORE, 'readwrite').objectStore(STORE).put(toRaw(d))
}

async function dbDelete(id: string) {
  const db = await openDb()
  db.transaction(STORE, 'readwrite').objectStore(STORE).delete(id)
}

export function useDapoDesigns() {
  const designs = useState<DapoDesign[]>('dapo-designs', () => [])
  const activeId = useState<string | null>('dapo-active', () => null)
  const active = computed(() => designs.value.find(d => d.id === activeId.value) ?? null)

  async function load() {
    try {
      designs.value = await dbAll()
      if (designs.value.length && !activeId.value) activeId.value = designs.value[0].id
    } catch { /* IndexedDB not available: work in memory only */ }
  }

  function add(design: Omit<DapoDesign, 'id'>) {
    const id = crypto.randomUUID?.() ?? String(Date.now())
    const d = { id, ...design }
    designs.value.push(d)
    activeId.value = id
    dbPut(d).catch(() => {})
  }

  function remove(id: string) {
    designs.value = designs.value.filter(d => d.id !== id)
    if (activeId.value === id) activeId.value = designs.value[0]?.id ?? null
    dbDelete(id).catch(() => {})
  }

  function update(id: string, patch: Partial<Omit<DapoDesign, 'id'>>) {
    const d = designs.value.find(d => d.id === id)
    if (d) { Object.assign(d, patch); dbPut(d).catch(() => {}) }
  }

  return { designs, activeId, active, load, add, remove, update }
}

/**
 * Reads an image file (SVG, PNG, JPG, WebP…) and rasterises it into a square PNG
 * of RASTER_SIZE px with a transparent background. Heavy SVGs thus become a
 * light texture for the compositor: the 3D transforms no longer have to
 * recompute the vectors on every frame.
 */
export async function rasterizeImageFile(file: File, size = RASTER_SIZE): Promise<string> {
  const isSvg = file.type === 'image/svg+xml' || file.name.toLowerCase().endsWith('.svg')
  if (!isSvg && !file.type.startsWith('image/')) throw new Error('Upload an SVG or an image (PNG, JPG, WebP)')

  const url = URL.createObjectURL(file)
  try {
    const img = await new Promise<HTMLImageElement>((resolve, reject) => {
      const i = new Image()
      i.onload = () => resolve(i)
      i.onerror = () => reject(new Error('Couldn\'t read the image'))
      i.src = url
    })
    const canvas = document.createElement('canvas')
    canvas.width = canvas.height = size
    const ctx = canvas.getContext('2d')!
    ctx.imageSmoothingQuality = 'high'
    // "cover": fills the whole square; the dapo's outline then cuts out the star
    const iw = img.naturalWidth || size, ih = img.naturalHeight || size
    const s = Math.max(size / iw, size / ih)
    const w = iw * s, h = ih * s
    ctx.drawImage(img, (size - w) / 2, (size - h) / 2, w, h)
    return canvas.toDataURL('image/png')
  } finally {
    URL.revokeObjectURL(url)
  }
}
