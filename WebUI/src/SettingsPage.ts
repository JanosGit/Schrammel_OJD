import backsideUrl from '../../BinaryResources/Graphics/backside.svg';
import settingsIconUrl from '../../BinaryResources/Graphics/grommet-icons/settings-option.svg';
import { currentView, showView } from './Views';

/** The object created by OJDWebEditor::getPluginInfo() */
interface PluginInfo {
  version: string;
  commit: string;
  branch: string;
  buildDate: string;
}

/**
 * The info passed to WebBrowserComponent::Options::withInitialisationData. It's there before the page loads, so unlike
 * a native function call there's no need to wait for it. JUCE wraps each value into an array. Without the plugin, e.g.
 * on the Vite dev server, it doesn't exist.
 */
function getPluginInfo(): PluginInfo | undefined {
  const data = window.__JUCE__.initialisationData as unknown as { pluginInfo?: PluginInfo[] };
  return data.pluginInfo?.[0];
}

/** Fills the settings page, the backside of the pedal, and connects the button that shows and hides it */
export function setupSettingsPage(): void {
  // These graphics don't need to be changed from code, so plain images are enough, unlike for the pedal
  document.querySelector<HTMLImageElement>('#backside')!.src = backsideUrl;
  document.querySelector<HTMLImageElement>('#settings-icon')!.src = settingsIconUrl;

  const info = getPluginInfo();
  document.getElementById('info-version')!.textContent = info?.version ?? '–';
  document.getElementById('info-commit')!.textContent = info?.commit ?? '–';
  document.getElementById('info-branch')!.textContent = info?.branch ?? '';
  document.getElementById('info-build-date')!.textContent = info?.buildDate ?? '–';
  document.getElementById('info-branch-line')!.hidden = !info?.branch;

  document.getElementById('settings-button')!.addEventListener('click', () => {
    showView(currentView() === 'pedal' ? 'settings' : 'pedal');
  });
}
