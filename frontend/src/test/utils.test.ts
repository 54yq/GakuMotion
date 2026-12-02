import { describe, expect, it } from 'vitest'
import { cn } from '@/lib/utils'

describe('cn twMerge safety', () => {
  it('preserves text-gaku-* font sizes alongside text-* color utilities', () => {
    for (const sizeClass of [
      'text-gaku-micro',
      'text-gaku-xs',
      'text-gaku-sm',
      'text-gaku-base',
      'text-gaku-md',
      'text-gaku-lg',
      'text-gaku-title',
    ]) {
      expect(cn(sizeClass, 'text-primary')).toBe(`${sizeClass} text-primary`)
      expect(cn('text-foreground', sizeClass)).toBe(`text-foreground ${sizeClass}`)
    }
  })

  it('still resolves conflicting font-size utilities cleanly', () => {
    expect(cn('text-gaku-sm', 'text-gaku-lg')).toBe('text-gaku-lg')
    expect(cn('text-sm', 'text-gaku-md')).toBe('text-gaku-md')
  })
})
