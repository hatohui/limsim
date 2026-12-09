export type Platform = 'windows' | 'linux'

export type Channel = 'release' | 'dev'

const REPO_RELEASES_BASE = 'https://github.com/hatohui/limsim/releases'

const ARCHIVES: Record<Platform, string> = {
  windows: 'limsim-windows-x64.zip',
  linux: 'limsim-linux-x64.tar.gz',
}

export const PLATFORM_LABELS: Record<Platform, string> = {
  windows: 'Windows',
  linux: 'Linux',
}

export function detectPlatform(): Platform {
  if (typeof navigator === 'undefined') {
    return 'windows'
  }
  const ua = navigator.userAgent.toLowerCase()
  return ua.includes('linux') && !ua.includes('android') ? 'linux' : 'windows'
}

export function getArchiveName(platform: Platform): string {
  return ARCHIVES[platform]
}

export function getDownloadUrl(channel: Channel, platform: Platform): string {
  const archive = ARCHIVES[platform]
  if (channel === 'dev') {
    return `${REPO_RELEASES_BASE}/download/dev-latest/${archive}`
  }
  return `${REPO_RELEASES_BASE}/latest/download/${archive}`
}

export const RELEASES_URL = REPO_RELEASES_BASE
