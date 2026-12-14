import { render, screen, waitFor, within } from '@testing-library/react'
import userEvent from '@testing-library/user-event'
import { afterEach, beforeEach, describe, expect, it, vi } from 'vitest'
import { CameraPage } from '@/motion/pages/CameraPage'
import { DeveloperPage } from '@/motion/pages/DeveloperPage'
import { StagePage } from '@/motion/pages/StagePage'
import { SettingsPage } from '@/motion/pages/SettingsPage'
import { MotionPage } from '@/motion/pages/MotionPage'
import { setMotionBridge } from '@/motion/bridge'
import { MotionMockBridgeClient } from '@/motion/mock'
import { motionStore } from '@/motion/store'

let bridge: MotionMockBridgeClient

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

describe('CameraPage', () => {
  it('applies mode changes through the pending acknowledgement flow', async () => {
    const user = userEvent.setup()
    const spy = vi.spyOn(bridge, 'request')
    render(<CameraPage />)
    await user.click(screen.getByRole('combobox', { name: '镜头模式' }))
    await user.click(await screen.findByRole('option', { name: '跟随' }))
    await waitFor(() => expect(motionStore.getState().cameraPending).toBe(false))
    expect(motionStore.getState().camera.settings.mode).toBe(2)
    expect(motionStore.getState().camera.settings.followBehavior).toBe(1)
    expect(spy.mock.calls.some((call) => call[0] === 'camera.set')).toBe(true)
  })

  it('saves camera settings explicitly', async () => {
    const user = userEvent.setup()
    const spy = vi.spyOn(bridge, 'request')
    render(<CameraPage />)
    await user.click(screen.getByRole('button', { name: '保存镜头设置' }))
    expect(spy.mock.calls.some((call) => call[0] === 'camera.save')).toBe(true)
  })
})

describe('StagePage', () => {
  it('sends scene music changes through stage settings in both directions', async () => {
    const user = userEvent.setup()
    const request = vi.spyOn(bridge, 'request')
    render(<StagePage />)
    const checkbox = screen.getByRole('checkbox', { name: '屏蔽场景音乐' })
    expect(checkbox).not.toBeChecked()

    await user.click(checkbox)
    expect(checkbox).toBeChecked()
    expect(request).toHaveBeenCalledWith('stage.set', {
      settings: expect.objectContaining({ muteNativeBgm: true }),
    })

    await user.click(checkbox)
    expect(checkbox).not.toBeChecked()
    expect(request).toHaveBeenLastCalledWith('stage.set', {
      settings: expect.objectContaining({ muteNativeBgm: false }),
    })
  })

  it('saves either scene music state as the Photography default', async () => {
    const user = userEvent.setup()
    const request = vi.spyOn(bridge, 'request')
    render(<StagePage />)
    const checkbox = screen.getByRole('checkbox', { name: '屏蔽场景音乐' })
    const save = screen.getByRole('button', { name: '保存为摄影默认' })

    await user.click(checkbox)
    await user.click(save)
    expect(request).toHaveBeenCalledWith('stage.saveSceneMusicDefault', { muted: true })
    expect(await screen.findByText('已保存默认静音')).toBeInTheDocument()

    await user.click(checkbox)
    await user.click(save)
    expect(request).toHaveBeenCalledWith('stage.saveSceneMusicDefault', { muted: false })
    expect(await screen.findByText('已保存默认播放')).toBeInTheDocument()
  })

  it('toggles lighting and keeps the native camera shadow linkage', async () => {
    const user = userEvent.setup()
    render(<StagePage />)
    await user.click(screen.getByRole('checkbox', { name: '光影效果' }))
    await waitFor(() => expect(motionStore.getState().camera.settings.actorShadowExperimentMode).toBe(2))
    expect(motionStore.getState().stage.settings.lightingEffectsEnabled).toBe(false)
  })

  it('switches to solid background with green-screen defaults', async () => {
    const user = userEvent.setup()
    render(<StagePage />)
    await user.click(screen.getByRole('checkbox', { name: '场景背景' }))
    await waitFor(() => expect(motionStore.getState().stage.settings.hideBackground).toBe(true))
    const settings = motionStore.getState().stage.settings
    expect(settings.greenScreenActive).toBe(true)
    expect(settings.overrideCameraClear).toBe(true)
  })
})

describe('DeveloperPage', () => {
  it('omits the retired physics control', () => {
    render(<DeveloperPage />)
    expect(screen.queryByRole('checkbox', { name: 'BeforeQuartz' })).toBeNull()
  })

  it('toggles the current native sound-effects setting via experiments.set', async () => {
    const user = userEvent.setup()
    render(<DeveloperPage />)
    const checkbox = screen.getByRole('checkbox', { name: '屏蔽游戏音效' })
    expect(checkbox).toBeChecked()
    await user.click(checkbox)
    await waitFor(() => expect(motionStore.getState().experiments.settings.muteNativeSoundEffects).toBe(false))
  })
})

describe('SettingsPage', () => {
  it('shows the effective primary physics backend separately from the preference', () => {
    render(<SettingsPage primaryPhysics="原生异常" />)
    expect(screen.getByText('原生异常')).toBeInTheDocument()
  })

  it('lists the static hotkey table and switches physics backend', async () => {
    const user = userEvent.setup()
    render(<SettingsPage />)
    expect(screen.getByText('Ctrl + M')).toBeInTheDocument()
    expect(screen.getByText('F9')).toBeInTheDocument()
    expect(screen.getByText('Shift + F11')).toBeInTheDocument()
    await user.click(screen.getByRole('combobox', { name: '物理引擎' }))
    expect(screen.queryByRole('option', { name: '内建物理' })).not.toBeInTheDocument()
    await user.click(await screen.findByRole('option', { name: '关闭' }))
    await waitFor(() => expect(motionStore.getState().physicsBackend).toBe(0))
    await user.click(screen.getByRole('combobox', { name: '物理引擎' }))
    await user.click(await screen.findByRole('option', { name: '原生物理（默认，实验性）' }))
    await waitFor(() => expect(motionStore.getState().physicsBackend).toBe(2))
  })
})

describe('MotionPage', () => {
  it('selects the drive actor, expands ensemble & bone sections, and labels phase1 unsupported badges', async () => {
    bridge.close()
    bridge = new MotionMockBridgeClient({ capabilityProfile: 'phase1' })
    setMotionBridge(bridge)
    motionStore.reset()
    await motionStore.start()

    const user = userEvent.setup()
    render(<MotionPage />)
    await user.click(screen.getByRole('combobox', { name: '驱动角色' }))
    await user.click(await screen.findByRole('option', { name: '凛' }))
    await waitFor(() => expect(motionStore.getState().actors.targetLabel).toBe('凛'))
    await user.click(screen.getByText('多人舞台（最多3人）'))
    expect(screen.getByTestId('ensemble-section')).toBeInTheDocument()
    await user.click(screen.getByText('高级动作设置'))
    expect(screen.getByTestId('bone-section')).toBeInTheDocument()
    expect(within(screen.getByTestId('ensemble-section')).getByText('主槽（音频与运镜）')).toBeInTheDocument()
    expect(screen.getAllByText('待迁移').length).toBeGreaterThan(0)
  })

  it('commits facial weight changes and saves them', async () => {
    const user = userEvent.setup()
    const spy = vi.spyOn(bridge, 'request')
    render(<MotionPage />)
    const section = screen.getByRole('button', { name: /表情幅度/ })
    expect(section).toHaveAttribute('aria-expanded', 'false')
    expect(screen.queryByRole('slider', { name: '表情幅度 整体' })).not.toBeInTheDocument()
    await user.click(section)
    const slider = screen.getByRole('slider', { name: '表情幅度 整体' })
    slider.focus()
    await user.keyboard('{ArrowRight}')
    await waitFor(() => expect(spy.mock.calls.some((call) => call[0] === 'facial.setWeights')).toBe(true))
    await user.click(screen.getByRole('button', { name: '保存表情幅度' }))
    expect(spy.mock.calls.some((call) => call[0] === 'facial.save')).toBe(true)
  })
})
