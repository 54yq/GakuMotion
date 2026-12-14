import { act, fireEvent, render, renderHook, screen } from '@testing-library/react'
import { afterEach, beforeEach, expect, it, vi } from 'vitest'
import { setMotionBridge } from '@/motion/bridge'
import { MotionMockBridgeClient } from '@/motion/mock'
import { motionStore } from '@/motion/store'
import { MotionPage } from '@/motion/pages/MotionPage'
import { useForkWorkspace } from '@/motion/components/ForkWorkspace'
import type { ForkState } from '@/motion/protocol'

let bridge: MotionMockBridgeClient
let snapshot: ForkState

beforeEach(async () => {
  bridge = new MotionMockBridgeClient()
  setMotionBridge(bridge)
  motionStore.reset()
  await motionStore.start()
  const preview = renderHook(() => useForkWorkspace(true))
  snapshot = preview.result.current.state!
  preview.unmount()
  motionStore.getState().capabilities.push('fork.get')
  vi.useFakeTimers()
})

afterEach(() => {
  bridge.close()
  motionStore.reset()
  setMotionBridge(null)
  vi.restoreAllMocks()
  vi.useRealTimers()
})

function Page() {
  const workspace = useForkWorkspace()
  return <MotionPage fork={workspace.state} forkCommand={workspace.command} />
}

async function advance(ms = 450) {
  await act(async () => { await vi.advanceTimersByTimeAsync(ms) })
}

it('keeps the same advanced controls and selected actor through intermittent refresh failures', async () => {
  const request = vi.spyOn(bridge, 'request').mockResolvedValue(snapshot)
  render(<Page />)
  await advance(0)
  fireEvent.click(screen.getByText('高级动作设置'))
  const select = screen.getByLabelText('校正角色')
  fireEvent.change(select, { target: { value: '102' } })
  select.focus()
  for (let i = 0; i < 4; i++) {
    request.mockRejectedValueOnce(new Error('temporary read failure'))
    await advance()
    expect(select).toBeInTheDocument()
    await advance()
    expect(screen.getByLabelText('校正角色')).toBe(select)
    expect(select).toHaveFocus()
    expect(select).toHaveValue('102')
  }
})

it('clears the old actor on scene changes and ignores late replies', async () => {
  const request = vi.spyOn(bridge, 'request').mockResolvedValue(snapshot)
  const { result } = renderHook(() => useForkWorkspace())
  await advance(0)
  expect(result.current.state?.session).toBe(1)
  let finish!: (s: ForkState) => void
  request.mockImplementationOnce(() => new Promise<ForkState>(resolve => { finish = resolve }))
  await advance()
  request.mockRejectedValueOnce(new Error('waiting for new scene'))
  act(() => bridge.push('loaded.changed', { ...motionStore.getState().loaded, injectionSession: 2 }))
  await act(async () => finish(snapshot))
  expect(result.current.state).toBeNull()
  request.mockResolvedValue({ ...snapshot, session: 2, arms: [] })
  await advance()
  expect(result.current.state?.session).toBe(2)
  expect(result.current.state?.arms).toEqual([])
})

it('warns on prolonged failures, blocks stale writes and recovers on the next valid reply', async () => {
  const request = vi.spyOn(bridge, 'request').mockResolvedValue(snapshot)
  const { result } = renderHook(() => useForkWorkspace())
  await advance(0)
  request.mockRejectedValue(new Error('offline'))
  await advance(3 * 450)
  expect(result.current.state).toBe(snapshot)
  expect(result.current.error).toContain('重试')
  await act(async () => { expect(await result.current.command('motion.auxMode', { value: 1 })).toBe(false) })
  expect(request.mock.calls.every(([method]) => method === 'fork.get')).toBe(true)
  request.mockResolvedValue({ ...snapshot, auxMode: 2 })
  await advance()
  expect(result.current.error).toBe('')
  expect(result.current.state?.auxMode).toBe(2)
})

it('keeps calibration visible but disabled for an empty roster, then reuses the selected actor', async () => {
  const request = vi.spyOn(bridge, 'request').mockResolvedValue(snapshot)
  render(<Page />)
  await advance(0)
  fireEvent.click(screen.getByText('高级动作设置'))
  const select = screen.getByLabelText('校正角色')
  fireEvent.change(select, { target: { value: '102' } })
  request.mockResolvedValueOnce({ ...snapshot, arms: [] })
  await advance()
  expect(select).toBeDisabled()
  expect(screen.getByLabelText('前臂轴向校正')).toBeDisabled()
  expect(screen.getByLabelText('锁定前臂校正')).toBeDisabled()
  await advance()
  expect(select).toHaveValue('102')
  expect(screen.getByLabelText('前臂轴向校正')).toBeEnabled()
})

it('does not let an older poll undo the reply read after editing', async () => {
  const request = vi.spyOn(bridge, 'request').mockResolvedValue(snapshot)
  const { result } = renderHook(() => useForkWorkspace())
  await advance(0)
  let finish!: (s: ForkState) => void
  request.mockImplementationOnce(() => new Promise<ForkState>(resolve => { finish = resolve }))
  await advance()
  request.mockResolvedValueOnce({}).mockResolvedValueOnce({ ...snapshot, auxMode: 2 })
  await act(async () => { await result.current.command('motion.auxMode', { value: 2 }) })
  await act(async () => finish(snapshot))
  expect(result.current.state?.auxMode).toBe(2)
})
