import { act, fireEvent, render, screen, waitFor, within } from '@testing-library/react'
import userEvent from '@testing-library/user-event'
import { afterEach, beforeEach, describe, expect, it, vi } from 'vitest'
import { TooltipProvider } from '@/components/ui/tooltip'
import { LiveControls, useForkWorkspace } from '@/motion/components/ForkWorkspace'
import { TransportBar } from '@/motion/components/TransportBar'
import { setMotionBridge } from '@/motion/bridge'
import { MotionMockBridgeClient } from '@/motion/mock'
import { motionStore } from '@/motion/store'

let bridge: MotionMockBridgeClient

function renderBar() {
  return render(
    <TooltipProvider>
      <TransportBar />
    </TooltipProvider>,
  )
}

beforeEach(async () => {
  bridge = new MotionMockBridgeClient()
  setMotionBridge(bridge)
  motionStore.reset()
  await motionStore.start()
})

afterEach(() => {
  bridge.close()
  motionStore.reset()
  setMotionBridge(null)
  vi.restoreAllMocks()
})

describe('TransportBar', () => {
  it('shows the stopped state and disables playback without a clip', () => {
    renderBar()
    expect(screen.getByTestId('transport-title')).toHaveTextContent('未加载曲目')
    expect(screen.getByRole('button', { name: '播放' })).toBeDisabled()
    expect(screen.getByRole('button', { name: '预览第一帧' })).toBeDisabled()
    expect(screen.getByRole('button', { name: '快退' })).toBeDisabled()
    expect(screen.getByRole('button', { name: '快进' })).toBeDisabled()
    expect(screen.getByRole('slider', { name: '播放进度' })).toHaveAttribute('data-disabled', '')
    // Secondary prev/next controls are tucked inside PrecisionControlPanel, not in the center main bar
    expect(screen.queryByRole('button', { name: '上一曲' })).not.toBeInTheDocument()
  })

  it('plays, pauses, fast-forwards, rewinds, and stops a loaded motion', async () => {
    await motionStore.selectMotion('hikari-no-saki', false)
    const user = userEvent.setup()
    renderBar()
    expect(screen.getByTestId('transport-title')).toHaveTextContent('輝きの先へ')
    await user.click(screen.getByRole('button', { name: '播放' }))
    await waitFor(() => expect(motionStore.getState().player.state).toBe('playing'))

    await user.click(screen.getByRole('button', { name: '快进' }))
    await waitFor(() => expect(motionStore.getState().player.time).toBeGreaterThanOrEqual(4.9))

    await user.click(screen.getByRole('button', { name: '快退' }))
    await waitFor(() => expect(motionStore.getState().player.time).toBeLessThan(1.5))

    await user.click(screen.getByRole('button', { name: '暂停' }))
    await waitFor(() => expect(motionStore.getState().player.state).toBe('paused'))

    await user.click(screen.getByRole('button', { name: '停止' }))
    await waitFor(() => expect(motionStore.getState().player.state).toBe('stopped'))
  })

  it('previews frame zero of the current motion without reloading it', async () => {
    await motionStore.selectMotion('hikari-no-saki', false)
    await motionStore.play()
    await motionStore.seekRelative(5)
    const spy = vi.spyOn(bridge, 'request')
    renderBar()
    await userEvent.setup().click(screen.getByRole('button', { name: '预览第一帧' }))
    await waitFor(() => expect(motionStore.getState().player).toMatchObject({ state: 'paused', time: 0 }))
    expect(spy.mock.calls).toEqual([['player.seekFrame', { frame: 0 }]])
    expect(motionStore.getState().loaded.motionKey).toBe('hikari-no-saki')
  })

  it('runs the three-stage scrub from the full-width slider keyboard interaction', async () => {
    await motionStore.selectMotion('hikari-no-saki', false)
    const spy = vi.spyOn(bridge, 'request')
    renderBar()
    const slider = screen.getByRole('slider', { name: '播放进度' })
    slider.focus()
    const user = userEvent.setup()
    await user.keyboard('{ArrowRight}')
    await waitFor(() => expect(motionStore.getState().scrub.active).toBe(false))
    const methods = spy.mock.calls.map((call) => call[0])
    expect(methods).toContain('player.scrubBegin')
    expect(methods).toContain('player.scrubEnd')
    expect(methods.indexOf('player.scrubBegin')).toBeLessThan(methods.indexOf('player.scrubEnd'))
  })

  it('holds the committed slider target while native reports an in-flight scrub', async () => {
    await motionStore.selectMotion('hikari-no-saki', false)
    renderBar()
    const slider = screen.getByRole('slider', { name: '播放进度' })
    await act(async () => motionStore.scrubStart(8))
    vi.spyOn(bridge, 'request').mockImplementationOnce(() => new Promise(() => {}))
    act(() => motionStore.scrubCommit(12))
    expect(slider).toHaveAttribute('aria-valuenow', '12')
    await act(async () => { await bridge.request('player.scrubUpdate', { seconds: 9 }) })
    expect(slider).toHaveAttribute('aria-valuenow', '12')
    act(() => bridge.push('player.stateChanged', { ...motionStore.getState().player, time: 12, scrubbing: true }))
    expect(motionStore.getState().scrub.pending).toBe(true)
    await act(async () => { await bridge.request('player.scrubEnd', { seconds: 12 }) })
    expect(motionStore.getState().scrub.pending).toBeUndefined()
  })

  it('keeps the original Live slider at the target until the new time arrives', () => {
    const request = vi.fn(async () => {})
    function Fixture({ time }: { time: number }) {
      const { state } = useForkWorkspace(true)
      return state && <LiveControls state={{ ...state, active: false, liveTime: time }} command={request} />
    }
    const { rerender } = render(<Fixture time={8} />)
    const slider = screen.getByRole('slider', { name: /原 Live 进度/ })
    fireEvent.change(slider, { target: { value: '26' } })
    fireEvent.pointerUp(slider)
    rerender(<Fixture time={9} />)
    expect(slider).toHaveValue('26')
    expect(request).toHaveBeenCalledWith('live.seek', { value: 26 }, true)
    rerender(<Fixture time={26} />)
    rerender(<Fixture time={27} />)
    expect(slider).toHaveValue('27')
  })

  it('opens precision control panel for frame stepping, time/frame seek, and fine speed', async () => {
    await motionStore.selectMotion('hikari-no-saki', false)
    const spy = vi.spyOn(bridge, 'request')
    const user = userEvent.setup()
    renderBar()

    await user.click(screen.getByTestId('precision-control-trigger'))
    const panel = screen.getByTestId('precision-control-panel')
    expect(panel).toBeInTheDocument()

    // Invalid time & out-of-range frame checks
    const timeInput = within(panel).getByRole('textbox', { name: '时间定位' })
    await user.clear(timeInput)
    await user.type(timeInput, 'abc{Enter}')
    expect(within(panel).getByTestId('transport-navigation-error')).toHaveTextContent('时间格式无效')

    const frameInput = within(panel).getByRole('textbox', { name: '动作帧定位' })
    await user.clear(frameInput)
    await user.type(frameInput, '999999{Enter}')
    expect(within(panel).getByTestId('transport-navigation-error')).toHaveTextContent('帧号超出范围')

    await user.clear(frameInput)
    await user.type(frameInput, '120{Enter}')
    await waitFor(() => expect(within(panel).queryByTestId('transport-navigation-error')).not.toBeInTheDocument())

    // Step frame & fine speed nudge
    await user.click(within(panel).getByRole('button', { name: '下一帧' }))
    expect(spy.mock.calls.some((c) => c[0] === 'player.stepFrame')).toBe(true)

    await user.click(within(panel).getByRole('button', { name: '+0.05x' }))
    await waitFor(() => expect(motionStore.getState().player.speed).toBeCloseTo(1.05))
    expect(within(panel).queryByRole('combobox', { name: '播放模式' })).not.toBeInTheDocument()

    // Close panel does not affect playback/loaded state
    await user.click(within(panel).getByRole('button', { name: '关闭精细控制' }))
    expect(screen.queryByTestId('precision-control-panel')).not.toBeInTheDocument()
    expect(motionStore.getState().loaded.motionKey).toBe('hikari-no-saki')
  })

  it('hot-cycles playMode and selects camera mode from badge popover', async () => {
    const user = userEvent.setup()
    renderBar()
    const before = motionStore.getState().player.playMode
    await user.click(screen.getByTestId('transport-playmode-toggle'))
    await waitFor(() => expect(motionStore.getState().player.playMode).toBe((before + 1) % 4))

    await user.click(screen.getByTestId('camera-mode-badge'))
    await user.click(await screen.findByRole('menuitemradio', { name: '跟随' }))
    await waitFor(() => expect(motionStore.getState().camera.settings.mode).toBe(2))
  })

  it('disables prev/next inside precision panel while ensemble is active', async () => {
    await motionStore.selectMotion('hikari-no-saki', false)
    const user = userEvent.setup()
    renderBar()
    await user.click(screen.getByTestId('precision-control-trigger'))

    expect(screen.getByRole('button', { name: '上一曲' })).toBeEnabled()
    bridge.push('ensemble.changed', { ...motionStore.getState().ensemble, active: true })
    await waitFor(() => expect(screen.getByRole('button', { name: '上一曲' })).toBeDisabled())
    expect(screen.getByRole('button', { name: '下一曲' })).toBeDisabled()
  })

  it('opens vertical volume popover and saves volume on slider commit', async () => {
    const spy = vi.spyOn(bridge, 'request')
    const user = userEvent.setup()
    renderBar()
    await user.click(screen.getByRole('button', { name: '音量控制' }))
    const slider = screen.getByRole('slider', { name: '音乐音量' })
    expect(slider).toHaveAttribute('aria-orientation', 'vertical')
    slider.focus()
    await user.keyboard('{ArrowDown}')
    const methods = spy.mock.calls.map((call) => call[0])
    expect(methods).toContain('player.setVolume')
    expect(methods).toContain('player.saveVolume')
    // Player state is published asynchronously after the command has been sent.
    await waitFor(() => expect(motionStore.getState().player.volume).toBeLessThan(1))
  })

  it('opens speed popover and applies speed preset', async () => {
    const user = userEvent.setup()
    renderBar()
    await user.click(screen.getByRole('button', { name: '播放速度' }))
    await user.click(screen.getByRole('button', { name: '1.5x' }))
    await waitFor(() => expect(motionStore.getState().player.speed).toBeCloseTo(1.5))
  })
})
