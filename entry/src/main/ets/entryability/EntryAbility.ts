import UIAbility from '@ohos.app.ability.UIAbility';
import hilog from '@ohos.hilog';
import window from '@ohos.window';
import { init } from 'libentry.so';

export default class EntryAbility extends UIAbility {
  onCreate(want, launchParam) {
    hilog.info(0x0000, 'testTag', '%{public}s', 'Ability onCreate');
  }

  onDestroy() {
    hilog.info(0x0000, 'testTag', '%{public}s', 'Ability onDestroy');
  }

  onWindowStageCreate(windowStage: window.WindowStage) {
    // Main window is created, set main page for this ability
    hilog.info(0x0000, 'testTag', '%{public}s', 'Ability onWindowStageCreate');
    this.context.cacheDir
    windowStage.loadContent('pages/Index', (err, data) => {
      const model = "HUAWEI:DBR-W00"
      const extStorageDir = "/storage/emulated/0";
      const externalFilesDir = "/storage/emulated/0/Android/data/org.ppsspp.ppsspp/files";
      const nativeLibDir = "";
      const additionalStorageDirs = "";
      const dataDir = this.context.filesDir;
      const apkFilePath = "appInfo.sourceDir";
      const cacheDir = this.context.cacheDir;
      init(
        model,
        0,
        "",
        apkFilePath,
        dataDir,
        extStorageDir,
        externalFilesDir,
        nativeLibDir,
        additionalStorageDirs,
        cacheDir,
        "shortcut",
        31,
        "DBR")

      if (err.code) {
        hilog.error(0x0000, 'testTag', 'Failed to load the content. Cause: %{public}s', JSON.stringify(err) ?? '');
        return;
      }
      hilog.info(0x0000, 'testTag', 'Succeeded in loading the content. Data: %{public}s', JSON.stringify(data) ?? '');
    });
  }

  onWindowStageDestroy() {
    // Main window is destroyed, release UI related resources
    hilog.info(0x0000, 'testTag', '%{public}s', 'Ability onWindowStageDestroy');
  }

  onForeground() {
    // Ability has brought to foreground
    hilog.info(0x0000, 'testTag', '%{public}s', 'Ability onForeground');
  }

  onBackground() {
    // Ability has back to background
    hilog.info(0x0000, 'testTag', '%{public}s', 'Ability onBackground');
  }
};
