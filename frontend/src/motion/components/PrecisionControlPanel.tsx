import * as React from 'react'
import {
  RiEqualizerFill,
  RiRefreshFill,
  RiSkipBackFill,
  RiSkipForwardFill,
} from '@remixicon/react'
import { Button } from '@/components/ui/button'
import {
  Dialog,
  DialogContent,
  DialogDescription,
  DialogHeader,
  DialogTitle,
} from '@/components/ui/dialog'
import {
  DropdownMenu,
  DropdownMenuContent,
  DropdownMenuGroup,
  DropdownMenuItem,
  DropdownMenuLabel,
  DropdownMenuRadioGroup,
  DropdownMenuRadioItem,
  DropdownMenuSeparator,
  DropdownMenuSub,
  DropdownMenuSubContent,
  DropdownMenuSubTrigger,
  DropdownMenuTrigger,
} from '@/components/ui/dropdown-menu'
import { Input } from '@/components/ui/input'
import type { ClockRunMode, ClockSource } from '../protocol'
import { motionStore, useMotionStore } from '../store'
import { formatTransportTime, framePosition, validTimeline } from '../time'

const SEEK_STEP_OPTIONS = [1, 5, 10, 15] as const
const FINE_SPEED_PRESETS = [0.25, 0.5, 0.75, 1.0, 1.25, 1.5, 2.0] as const
const CLOCK_SOURCE_OPTIONS: ReadonlyArray<readonly [ClockSource, string]> = [
  ['audio', '音频主时钟'],
  ['engine_delta', '引擎帧间隔'],
  ['fixed_step', '固定步进'],
  ['external', '外部时钟'],
]
const STEP_FPS_OPTIONS = [30, 60, 120] as const

function formatSpeedPreset(value: number): string {
  return value === 1 || value === 2 ? `${value.toFixed(1)}x` : `${value}x`
}

function PrecisionControlMenuBody({
  supports,
  onOpenJumpDialog,
}: {
  supports: (method: string) => boolean
  onOpenJumpDialog: () => void
}) {
  const player = useMotionStore((state) => state.player)
  const clock = useMotionStore((state) => state.clock)
  const loaded = useMotionStore((state) => state.loaded)
  const libraryEmpty = useMotionStore((state) => state.library.entries.length === 0)
  const seekStepSeconds = useMotionStore((state) => state.seekStepSeconds)

  const hasClip = validTimeline(player.totalFrames, player.fps)
  const framePos = hasClip ? framePosition(player.time, player.fps, player.totalFrames) : 0
  const maxFrame = hasClip ? player.totalFrames - 1 : 0

  const stepSpeed = (delta: number) => {
    const next = Math.min(Math.max(Math.round((player.speed + delta) * 100) / 100, 0.1), 3)
    void motionStore.setSpeed(next)
  }

  const matchedSpeedPreset = FINE_SPEED_PRESETS.find((preset) => Math.abs(player.speed - preset) < 0.005) ?? null
  const clockDisabled = !supports('clock.configure') || clock.leaseId > 0

  return (
    <>
      <DropdownMenuLabel className="tabular-nums" data-testid="transport-frame-info">
        {hasClip
          ? framePos === Math.floor(framePos)
            ? `动作帧 ${Math.floor(framePos)} / ${maxFrame} · ${Number(player.fps.toPrecision(6))} fps`
            : `帧间 ${framePos.toFixed(3)} / ${maxFrame} · ${Number(player.fps.toPrecision(6))} fps`
          : '尚未加载演出曲目'}
      </DropdownMenuLabel>
      <DropdownMenuSeparator />

      {/* 逐帧定位 */}
      <DropdownMenuSub>
        <DropdownMenuSubTrigger data-testid="precision-frame-submenu-trigger">
          逐帧定位
        </DropdownMenuSubTrigger>
        <DropdownMenuSubContent className="w-48">
          <DropdownMenuItem
            disabled={!hasClip || !supports('player.seekFrame')}
            onClick={() => void motionStore.seekFrame('0')}
          >
            首帧
          </DropdownMenuItem>
          <DropdownMenuItem
            closeOnClick={false}
            disabled={!hasClip || !supports('player.stepFrame')}
            onClick={() => void motionStore.stepFrame(-1)}
          >
            上一帧
          </DropdownMenuItem>
          <DropdownMenuItem
            closeOnClick={false}
            disabled={!hasClip || !supports('player.stepFrame')}
            onClick={() => void motionStore.stepFrame(1)}
          >
            下一帧
          </DropdownMenuItem>
          <DropdownMenuItem
            disabled={!hasClip || !supports('player.seekFrame')}
            onClick={() => void motionStore.seekFrame(String(maxFrame))}
          >
            末帧
          </DropdownMenuItem>
          <DropdownMenuSeparator />
          <DropdownMenuItem
            disabled={!hasClip || (!supports('player.seek') && !supports('player.seekFrame'))}
            onClick={onOpenJumpDialog}
          >
            精确时间 / 帧号跳转…
          </DropdownMenuItem>
        </DropdownMenuSubContent>
      </DropdownMenuSub>

      {/* 快进/快退步长 */}
      <DropdownMenuSub>
        <DropdownMenuSubTrigger data-testid="precision-step-submenu-trigger">
          <span>快进/快退步长</span>
          <span className="ml-auto text-xs tabular-nums text-muted-foreground">{seekStepSeconds}s</span>
        </DropdownMenuSubTrigger>
        <DropdownMenuSubContent className="w-36">
          <DropdownMenuRadioGroup
            value={seekStepSeconds}
            onValueChange={(value) => motionStore.setSeekStepSeconds(Number(value))}
          >
            {SEEK_STEP_OPTIONS.map((step) => (
              <DropdownMenuRadioItem key={step} value={step}>
                {step}s
              </DropdownMenuRadioItem>
            ))}
          </DropdownMenuRadioGroup>
        </DropdownMenuSubContent>
      </DropdownMenuSub>

      {/* 精细倍速调节 */}
      <DropdownMenuSub>
        <DropdownMenuSubTrigger data-testid="precision-speed-submenu-trigger">
          <span>精细倍速调节</span>
          <span className="ml-auto text-xs tabular-nums text-primary">{player.speed.toFixed(2)}x</span>
        </DropdownMenuSubTrigger>
        <DropdownMenuSubContent className="w-44">
          <DropdownMenuLabel className="flex items-center justify-between gap-2">
            <span>当前倍速</span>
            <span className="tabular-nums text-primary">{player.speed.toFixed(2)}x</span>
          </DropdownMenuLabel>
          <DropdownMenuSeparator />
          <DropdownMenuItem
            closeOnClick={false}
            disabled={!supports('player.setSpeed') || player.speed <= 0.1}
            onClick={() => stepSpeed(-0.05)}
          >
            -0.05x
          </DropdownMenuItem>
          <DropdownMenuItem
            closeOnClick={false}
            disabled={!supports('player.setSpeed') || player.speed >= 3}
            onClick={() => stepSpeed(0.05)}
          >
            +0.05x
          </DropdownMenuItem>
          <DropdownMenuItem
            disabled={!supports('player.setSpeed') || Math.abs(player.speed - 1) < 0.001}
            onClick={() => void motionStore.setSpeed(1)}
          >
            恢复 1.0x
          </DropdownMenuItem>
          <DropdownMenuSeparator />
          <DropdownMenuRadioGroup
            value={matchedSpeedPreset}
            onValueChange={(value) => {
              if (typeof value === 'number') void motionStore.setSpeed(value)
            }}
          >
            {FINE_SPEED_PRESETS.map((preset) => (
              <DropdownMenuRadioItem key={preset} value={preset} className="tabular-nums">
                {formatSpeedPreset(preset)}
              </DropdownMenuRadioItem>
            ))}
          </DropdownMenuRadioGroup>
        </DropdownMenuSubContent>
      </DropdownMenuSub>

      {/* 播放与时钟模式 */}
      <DropdownMenuSub>
        <DropdownMenuSubTrigger data-testid="clock-mode-trigger">
          <span>播放与时钟模式</span>
          <span className="ml-auto text-xs text-muted-foreground">
            {clock.runMode === 'recording' ? '供录制' : '实时'}
          </span>
        </DropdownMenuSubTrigger>
        <DropdownMenuSubContent className="w-48" data-testid="clock-mode-section">
          {clock.leaseId > 0 && (
            <>
              <DropdownMenuLabel className="text-amber-600 dark:text-amber-400">
                {clock.leaseOwner || '录制插件'} 接管中
              </DropdownMenuLabel>
              <DropdownMenuSeparator />
            </>
          )}
          <DropdownMenuLabel>运行模式</DropdownMenuLabel>
          <DropdownMenuRadioGroup
            value={clock.runMode}
            onValueChange={(value) => void motionStore.setClockRunMode(value as ClockRunMode)}
          >
            <DropdownMenuRadioItem
              value="realtime"
              data-testid="run-mode-realtime"
              disabled={!supports('clock.setRunMode') || clock.leaseId > 0}
            >
              实时模式
            </DropdownMenuRadioItem>
            <DropdownMenuRadioItem
              value="recording"
              data-testid="run-mode-recording"
              disabled={!supports('clock.setRunMode') || clock.leaseId > 0}
            >
              供录制模式
            </DropdownMenuRadioItem>
          </DropdownMenuRadioGroup>

          <DropdownMenuSeparator />
          <DropdownMenuLabel>时钟源</DropdownMenuLabel>
          <DropdownMenuRadioGroup
            value={clock.configuredSource}
            onValueChange={(value) => void motionStore.configureClock({ source: value as ClockSource })}
          >
            {CLOCK_SOURCE_OPTIONS.map(([sourceId, label]) => (
              <DropdownMenuRadioItem
                key={sourceId}
                value={sourceId}
                data-testid={`clock-source-${sourceId}`}
                disabled={clockDisabled}
              >
                {label}
              </DropdownMenuRadioItem>
            ))}
          </DropdownMenuRadioGroup>

          {(clock.runMode === 'recording' || clock.configuredSource === 'fixed_step') && (
            <>
              <DropdownMenuSeparator />
              <DropdownMenuLabel>步进帧率</DropdownMenuLabel>
              <DropdownMenuRadioGroup
                value={clock.fpsDenominator === 1 ? clock.fpsNumerator : 0}
                onValueChange={(value) =>
                  void motionStore.configureClock({ fpsNumerator: Number(value), fpsDenominator: 1 })
                }
              >
                {STEP_FPS_OPTIONS.map((fpsVal) => (
                  <DropdownMenuRadioItem
                    key={fpsVal}
                    value={fpsVal}
                    className="tabular-nums"
                    disabled={clockDisabled}
                  >
                    {fpsVal} fps
                  </DropdownMenuRadioItem>
                ))}
              </DropdownMenuRadioGroup>
            </>
          )}
        </DropdownMenuSubContent>
      </DropdownMenuSub>

      <DropdownMenuSeparator />

      {/* 曲目控制 */}
      <DropdownMenuGroup>
        <DropdownMenuLabel>曲目控制</DropdownMenuLabel>
        <DropdownMenuItem
          disabled={libraryEmpty || !supports('player.cycle')}
          onClick={() => void motionStore.cycle(-1)}
        >
          <RiSkipBackFill className="mr-2 size-3.5 text-muted-foreground" />
          上一曲
        </DropdownMenuItem>
        <DropdownMenuItem
          disabled={libraryEmpty || !supports('player.cycle')}
          onClick={() => void motionStore.cycle(1)}
        >
          <RiSkipForwardFill className="mr-2 size-3.5 text-muted-foreground" />
          下一曲
        </DropdownMenuItem>
        <DropdownMenuItem
          disabled={loaded.motionKey === '' || loaded.sourceMissing || !supports('player.reload')}
          onClick={() => void motionStore.reloadMotion()}
        >
          <RiRefreshFill className="mr-2 size-3.5 text-muted-foreground" />
          重载当前曲目
        </DropdownMenuItem>
      </DropdownMenuGroup>
    </>
  )
}

function PrecisionJumpDialogBody({
  navigationError,
  supports,
}: {
  navigationError: string | null
  supports: (method: string) => boolean
}) {
  const player = useMotionStore((state) => state.player)
  const loaded = useMotionStore((state) => state.loaded)

  const hasClip = validTimeline(player.totalFrames, player.fps)
  const framePos = hasClip ? framePosition(player.time, player.fps, player.totalFrames) : 0
  const maxFrame = hasClip ? player.totalFrames - 1 : 0

  const [timeText, setTimeText] = React.useState(() => formatTransportTime(player.time))
  const [editingTime, setEditingTime] = React.useState(false)
  const [frameText, setFrameText] = React.useState(() => String(Math.floor(framePos)))
  const [editingFrame, setEditingFrame] = React.useState(false)
  const identity = `${loaded.motionKey}:${loaded.generation}:${loaded.injectionSession}`

  React.useEffect(() => {
    setEditingTime(false)
    setEditingFrame(false)
  }, [identity])

  React.useEffect(() => {
    if (!editingTime) setTimeText(formatTransportTime(player.time))
  }, [player.time, editingTime])

  React.useEffect(() => {
    if (!editingFrame) setFrameText(String(Math.floor(framePos)))
  }, [framePos, editingFrame])

  const commitTime = () => {
    setEditingTime(false)
    void motionStore.seekTime(timeText)
  }

  const commitFrame = () => {
    setEditingFrame(false)
    void motionStore.seekFrame(frameText)
  }

  return (
    <div className="space-y-3">
      <div className="grid grid-cols-1 gap-3 sm:grid-cols-2">
        <div className="space-y-1.5">
          <label className="text-xs text-muted-foreground" htmlFor="precision-jump-time-input">
            时间 (秒或 mm:ss.mmm)
          </label>
          <div className="flex gap-1.5">
            <Input
              id="precision-jump-time-input"
              className="h-8 px-2 text-xs tabular-nums"
              aria-label="时间定位"
              value={timeText}
              disabled={!hasClip || !supports('player.seek')}
              onFocus={() => setEditingTime(true)}
              onChange={(event) => setTimeText(event.target.value)}
              onKeyDown={(event) => {
                if (event.key === 'Enter') commitTime()
                else if (event.key === 'Escape') {
                  setEditingTime(false)
                  setTimeText(formatTransportTime(player.time))
                }
              }}
            />
            <Button
              type="button"
              variant="secondary"
              size="sm"
              className="h-8 shrink-0 px-2.5 text-xs"
              aria-label="定位时间"
              disabled={!hasClip || !supports('player.seek')}
              onClick={commitTime}
            >
              定位
            </Button>
          </div>
        </div>

        <div className="space-y-1.5">
          <label className="text-xs text-muted-foreground" htmlFor="precision-jump-frame-input">
            动作帧 (0 – {maxFrame})
          </label>
          <div className="flex gap-1.5">
            <Input
              id="precision-jump-frame-input"
              className="h-8 px-2 text-xs tabular-nums"
              aria-label="动作帧定位"
              value={frameText}
              disabled={!hasClip || !supports('player.seekFrame')}
              onFocus={() => setEditingFrame(true)}
              onChange={(event) => setFrameText(event.target.value)}
              onKeyDown={(event) => {
                if (event.key === 'Enter') commitFrame()
                else if (event.key === 'Escape') {
                  setEditingFrame(false)
                  setFrameText(String(Math.floor(framePos)))
                }
              }}
            />
            <Button
              type="button"
              variant="secondary"
              size="sm"
              className="h-8 shrink-0 px-2.5 text-xs"
              aria-label="定位动作帧"
              disabled={!hasClip || !supports('player.seekFrame')}
              onClick={commitFrame}
            >
              定位
            </Button>
          </div>
        </div>
      </div>

      {navigationError && (
        <div
          className="rounded-md border border-destructive/40 bg-destructive/10 px-2.5 py-1.5 text-xs text-destructive"
          role="alert"
          data-testid="transport-navigation-error"
        >
          {navigationError}
        </div>
      )}
    </div>
  )
}

export function PrecisionControlPanel({
  open,
  jumpOpen,
  navigationError,
  supports,
}: {
  open: boolean
  jumpOpen: boolean
  navigationError: string | null
  supports: (method: string) => boolean
}) {
  return (
    <>
      <DropdownMenu open={open} onOpenChange={(next) => motionStore.setPrecisionPanelOpen(next)}>
        <DropdownMenuTrigger
          render={
            <Button
              type="button"
              variant={open ? 'default' : 'outline'}
              size="icon"
              className="relative size-8 rounded-md"
              aria-label="精细控制"
              title="精细播放控制"
              data-testid="precision-control-trigger"
            >
              <RiEqualizerFill className="size-4" />
              {navigationError && !open && !jumpOpen && (
                <span
                  aria-hidden="true"
                  className="absolute -right-0.5 -top-0.5 size-2 rounded-full bg-destructive"
                />
              )}
            </Button>
          }
        />
        <DropdownMenuContent side="top" align="end" sideOffset={8} className="w-60" data-testid="precision-control-menu">
          <PrecisionControlMenuBody
            supports={supports}
            onOpenJumpDialog={() => {
              motionStore.setPrecisionPanelOpen(false)
              motionStore.setPrecisionJumpOpen(true)
            }}
          />
        </DropdownMenuContent>
      </DropdownMenu>

      <Dialog open={jumpOpen} onOpenChange={(next) => motionStore.setPrecisionJumpOpen(next)}>
        <DialogContent className="max-w-md" data-testid="precision-jump-dialog">
          <DialogHeader>
            <DialogTitle>精确时间 / 帧号跳转</DialogTitle>
            <DialogDescription>输入目标时间或 0 起始动作帧号进行定位。</DialogDescription>
          </DialogHeader>
          <PrecisionJumpDialogBody navigationError={navigationError} supports={supports} />
        </DialogContent>
      </Dialog>
    </>
  )
}
