import { render, screen, waitFor } from '@testing-library/react'
import userEvent from '@testing-library/user-event'
import { afterEach, beforeEach, describe, expect, it, vi } from 'vitest'
import { setMotionBridge, MotionMockBridgeClient } from '@/motion/bridge'
import MotionApp from '@/motion/components/MotionApp'
import { CapturePage } from '@/motion/pages/CapturePage'
import { motionStore } from '@/motion/store'

let bridge: MotionMockBridgeClient

beforeEach(async () => {
  bridge = new MotionMockBridgeClient()
  setMotionBridge(bridge)
  motionStore.reset()
  await motionStore.start()
})

afterEach(() => {
  vi.restoreAllMocks()
  bridge.close()
  motionStore.reset()
  setMotionBridge(null)
})

describe('Motion capture', () => {
  it('delegates a whole track to the native session and keeps it running across navigation', async () => {
    const user = userEvent.setup()
    await motionStore.selectMotion('hikari-no-saki', false)
    const rpc = vi.spyOn(bridge, 'request')
    render(<MotionApp />)
    const click = async (name: string) => user.click(await screen.findByRole('button', { name }))
    await click('拍摄')
    const start = await screen.findByRole('button', { name: '开始录制' })
    await waitFor(() => expect(start).toBeEnabled())
    await user.click(start)
    expect(await screen.findByRole('progressbar', { name: '录制进度' })).toBeVisible()
    expect(rpc).toHaveBeenCalledWith('capture.session', {
      op: 'start', whole: true, fps: 60, encoder: 'auto', size: 'fit1080', format: 'mp4',
      audio: true, audioCodec: 'aac', audioKbps: 256,
    })
    await click('舞台')
    expect(rpc).not.toHaveBeenCalledWith('capture.session', { op: 'stop' })
    await click('拍摄')
    await user.click(await screen.findByRole('tab', { name: '照片' }))
    expect(screen.getByRole('button', { name: '直接截图' })).toBeDisabled()
    await click('停止录制')
    await user.click(screen.getByRole('tab', { name: '游戏内录' }))
    expect(await screen.findByText(/preview\.mp4/)).toBeVisible()
    await click('打开文件夹')
    expect(rpc).toHaveBeenCalledWith('capture.session', { op: 'openMovie' })
    expect(rpc.mock.calls.some(([method]) => ['player.play', 'player.seek', 'performance.control'].includes(method))).toBe(false)
  })

  it('keeps manual recording and direct PNG available without a track and enforces the MP4-only ALAC rule', async () => {
    const user = userEvent.setup()
    const rpc = vi.spyOn(bridge, 'request')
    render(<CapturePage />)
    await screen.findByText(/请先在曲库载入/)
    const start = screen.getByRole('button', { name: '开始录制' })
    expect(start).toBeDisabled()
    const choose = async (name: string, value: string) => {
      await user.click(screen.getByRole('combobox', { name }))
      await user.click(await screen.findByRole('option', { name: value }))
    }
    await choose('录制方式', '手动录制')
    await choose('音频编码', 'ALAC 无损')
    await choose('视频格式', 'MKV')
    expect(screen.getByRole('combobox', { name: '音频编码' })).toHaveTextContent('AAC · 256 kbps')
    await choose('声音来源', '静音')
    expect(screen.getByRole('combobox', { name: '音频编码' })).toBeDisabled()
    await user.click(start)
    await user.click(await screen.findByRole('button', { name: '停止录制' }))
    expect(await screen.findByText(/preview\.mkv/)).toBeVisible()
    expect(rpc).toHaveBeenCalledWith('capture.session',
      expect.objectContaining({ op: 'start', whole: false, format: 'mkv', audioCodec: 'aac', audio: false }))
    await user.click(screen.getByRole('tab', { name: '照片' }))
    await user.click(screen.getByRole('button', { name: '直接截图' }))
    expect(await screen.findByText(/preview\.png/)).toBeVisible()
    await user.click(screen.getByRole('button', { name: '打开文件夹' }))
    expect(rpc).toHaveBeenCalledWith('capture.session', { op: 'openPhoto' })
    expect(rpc.mock.calls.some(([method]) => method === 'screenshot.capture')).toBe(false)
  })

  it.each([
    { available: true, busy: true, message: 'Stage 正在录制' },
    { available: false, busy: false, message: '未检测到拍摄服务' },
  ])('does not offer to stop another owner or start a conflicting capture ($message)', async blocked => {
    const status = await bridge.request('capture.session', { op: 'status' })
    vi.spyOn(bridge, 'request').mockResolvedValue({ ...status, canPlay: true, ...blocked })
    render(<CapturePage />)
    expect(await screen.findByText(blocked.message)).toBeVisible()
    expect(screen.queryByRole('button', { name: '停止录制' })).toBeNull()
    expect(screen.getByRole('button', { name: '开始录制' })).toBeDisabled()
    await userEvent.setup().click(screen.getByRole('tab', { name: '照片' }))
    expect(screen.getByRole('button', { name: '直接截图' })).toBeDisabled()
  })

  it('blocks another start while the owner is finalizing', async () => {
    const status = await bridge.request('capture.session', { op: 'status' })
    vi.spyOn(bridge, 'request').mockResolvedValue({ ...status, busy: true, owned: true, phase: 'finishing' })
    render(<CapturePage />)
    expect(await screen.findByText('正在写入文件')).toBeVisible()
    expect(screen.queryByRole('button', { name: '开始录制' })).toBeNull()
    expect(screen.getByRole('button', { name: '停止录制' })).toBeDisabled()
  })
})
