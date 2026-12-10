import * as React from 'react'
import { Button } from '@/components/ui/button'
import { Dialog, DialogContent, DialogFooter, DialogHeader, DialogTitle } from '@/components/ui/dialog'
import { Label } from '@/components/ui/label'

interface CoverEditorModalProps {
  open: boolean
  initialDataUrl?: string | null
  onOpenChange: (open: boolean) => void
  onSave: (dataUrl: string) => void
}

export function CoverEditorModal({ open, initialDataUrl, onOpenChange, onSave }: CoverEditorModalProps) {
  const [sourceUrl, setSourceUrl] = React.useState<string | null>(initialDataUrl ?? null)
  const [zoom, setZoom] = React.useState(1)
  const [offsetX, setOffsetX] = React.useState(0)
  const [offsetY, setOffsetY] = React.useState(0)
  const imgRef = React.useRef<HTMLImageElement | null>(null)
  const fileInputRef = React.useRef<HTMLInputElement | null>(null)

  React.useEffect(() => {
    if (open) {
      setSourceUrl(initialDataUrl ?? null)
      setZoom(1)
      setOffsetX(0)
      setOffsetY(0)
    }
  }, [open, initialDataUrl])

  const handleFileChange = (event: React.ChangeEvent<HTMLInputElement>) => {
    const file = event.target.files?.[0]
    if (!file) return
    const reader = new FileReader()
    reader.onload = () => {
      if (typeof reader.result === 'string') {
        setSourceUrl(reader.result)
        setZoom(1)
        setOffsetX(0)
        setOffsetY(0)
      }
    }
    reader.readAsDataURL(file)
  }

  const handleConfirm = () => {
    if (!sourceUrl || !imgRef.current) return
    const img = imgRef.current
    const size = 256
    const canvas = document.createElement('canvas')
    canvas.width = size
    canvas.height = size
    const ctx = canvas.getContext('2d')
    if (!ctx) return

    const naturalW = img.naturalWidth || size
    const naturalH = img.naturalHeight || size
    const baseScale = Math.max(size / naturalW, size / naturalH)
    const drawW = naturalW * baseScale * zoom
    const drawH = naturalH * baseScale * zoom
    const dx = (size - drawW) / 2 + (offsetX / 100) * (size / 2)
    const dy = (size - drawH) / 2 + (offsetY / 100) * (size / 2)

    ctx.fillStyle = '#111114'
    ctx.fillRect(0, 0, size, size)
    ctx.drawImage(img, dx, dy, drawW, drawH)
    onSave(canvas.toDataURL('image/jpeg', 0.88))
    onOpenChange(false)
  }

  return (
    <Dialog open={open} onOpenChange={onOpenChange}>
      <DialogContent className="sm:max-w-[400px]">
        <DialogHeader>
          <DialogTitle>专辑封面裁剪</DialogTitle>
        </DialogHeader>
        <div className="space-y-3 py-1">
          <div className="flex flex-col items-center gap-3">
            <div className="relative size-44 overflow-hidden rounded-lg border border-border bg-muted/40">
              {sourceUrl ? (
                <img
                  ref={imgRef}
                  src={sourceUrl}
                  alt="封面预览"
                  className="size-full object-cover select-none"
                  style={{
                    transform: `translate(${offsetX * 0.5}%, ${offsetY * 0.5}%) scale(${zoom})`,
                  }}
                />
              ) : (
                <div className="flex size-full items-center justify-center text-xs text-muted-foreground">
                  尚未选择图片
                </div>
              )}
            </div>
            <input
              ref={fileInputRef}
              type="file"
              accept="image/*"
              className="hidden"
              onChange={handleFileChange}
            />
            <Button variant="outline" size="sm" className="h-7 px-3 text-xs" onClick={() => fileInputRef.current?.click()}>
              选择本地图片…
            </Button>
          </div>

          {sourceUrl && (
            <div className="space-y-2 border-t border-border pt-2.5 text-xs">
              <div className="flex items-center gap-3">
                <Label className="w-12 text-xs text-muted-foreground">缩放</Label>
                <input type="range" min={1} max={3} step={0.05} value={zoom} onChange={(e) => setZoom(Number(e.target.value))} className="flex-1 accent-primary" />
                <span className="w-10 text-right font-mono tabular-nums">{zoom.toFixed(2)}x</span>
              </div>
              <div className="flex items-center gap-3">
                <Label className="w-12 text-xs text-muted-foreground">水平</Label>
                <input type="range" min={-100} max={100} step={2} value={offsetX} onChange={(e) => setOffsetX(Number(e.target.value))} className="flex-1 accent-primary" />
                <span className="w-10 text-right font-mono tabular-nums">{offsetX}%</span>
              </div>
              <div className="flex items-center gap-3">
                <Label className="w-12 text-xs text-muted-foreground">垂直</Label>
                <input type="range" min={-100} max={100} step={2} value={offsetY} onChange={(e) => setOffsetY(Number(e.target.value))} className="flex-1 accent-primary" />
                <span className="w-10 text-right font-mono tabular-nums">{offsetY}%</span>
              </div>
            </div>
          )}
        </div>
        <DialogFooter>
          <Button variant="outline" size="sm" onClick={() => onOpenChange(false)}>取消</Button>
          <Button size="sm" disabled={!sourceUrl} onClick={handleConfirm}>应用封面</Button>
        </DialogFooter>
      </DialogContent>
    </Dialog>
  )
}
