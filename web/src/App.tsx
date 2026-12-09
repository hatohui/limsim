import { useState } from 'react'
import {
  PLATFORM_LABELS,
  RELEASES_URL,
  detectPlatform,
  getArchiveName,
  getDownloadUrl,
  type Platform,
} from './downloads'
import './App.css'

const PLATFORMS: Platform[] = ['windows', 'linux']

function App() {
  const [platform, setPlatform] = useState<Platform>(detectPlatform)
  const archiveName = getArchiveName(platform)

  return (
    <main className="page">
      <header className="header">
        <h1>LIMSIM</h1>
        <p className="subtitle">Laboratory Management Simulator</p>
      </header>

      <div className="platform-toggle" role="group" aria-label="Target platform">
        {PLATFORMS.map((item) => (
          <button
            key={item}
            type="button"
            className={`platform-option${platform === item ? ' active' : ''}`}
            aria-pressed={platform === item}
            onClick={() => setPlatform(item)}
          >
            {PLATFORM_LABELS[item]}
          </button>
        ))}
      </div>

      <section className="actions" aria-label="Simulator downloads">
        <a
          className="download-button primary"
          href={getDownloadUrl('release', platform)}
        >
          <span className="button-title">Download Release</span>
          <span className="button-meta">Latest stable · {archiveName}</span>
        </a>

        <a
          className="download-button secondary"
          href={getDownloadUrl('dev', platform)}
        >
          <span className="button-title">Download Dev</span>
          <span className="button-meta">Rolling dev build · {archiveName}</span>
        </a>
      </section>

      <footer className="footer">
        <a href={RELEASES_URL} target="_blank" rel="noreferrer">
          All releases &amp; checksums on GitHub
        </a>
      </footer>
    </main>
  )
}

export default App
