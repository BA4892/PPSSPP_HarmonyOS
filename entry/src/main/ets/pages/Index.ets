import { hilog } from '@kit.PerformanceAnalysisKit';

import picker from '@ohos.file.picker';
import common from '@ohos.app.ability.common'
import { display, mediaquery, promptAction, window } from '@kit.ArkUI';
import { NativeApi } from 'libentry.so'


@Entry
@Component
struct Index {
  private xComponentContext: NativeApi | undefined;
  @State portraitFunc:mediaquery.MediaQueryResult|void|null = null;
  onBackPress() {
    if(this.xComponentContext){
      if(!this.xComponentContext.isAtTopLevel()){
        this.xComponentContext?.keyDown(0, 4, false)
        this.xComponentContext?.keyUp(0, 4)
        return true;
      }
    }
    return false;
  }
  processCommand(command:string, params:string){
    console.log("onPostCommand: ", command, params)
    if (command.startsWith("launchBrowser")) {
      return;
    }
    if (command.startsWith("launchEmail")) {
      return;
    }
    if(command.startsWith("browse_file") || command.startsWith("browse_file_audio") || command.startsWith("browse_file_zip")){
      let context = getContext(this) as common.Context; // 请确保getContext(this)返回结果为UIAbilityContext
      let documentPicker = new picker.DocumentViewPicker(context);
      let documentSelectOptions = new picker.DocumentSelectOptions();
      documentPicker.select(documentSelectOptions).then((documentSelectResult)=>{
        if(documentSelectResult.length > 0){
          this.xComponentContext?.sendRequestResult(parseInt(params), true, documentSelectResult[0], 0)
        }
      })
    }
    if(command == "toast"){
        promptAction.showToast({message: params})
    }
    if (command === "recreate") {
      let context = getContext(this) as common.Context;
      setTimeout(()=>{
        context.getApplicationContext().restartApp({
          bundleName: 'com.xiaobai.ppsspp',
          abilityName: 'EntryAbility'
        })
      }, 2000)
    }
    if (command === "restart") {
      let context = getContext(this) as common.Context;
      setTimeout(()=>{
        context.getApplicationContext().restartApp({
          bundleName: 'com.xiaobai.ppsspp',
          abilityName: 'EntryAbility'
        })
      }, 2000)

    }
    if (command === "finish" ) {
      let context = getContext(this) as common.Context;
      context.getApplicationContext().killAllProcesses()
    }
    if(command == 'rotate'){
      const rotString = this.xComponentContext?.queryConfig("screenRotation")
      this.changeOrientation(rotString)
    }
    if(command.startsWith("browse_folder")){
      let context = getContext(this) as common.Context; // 请确保getContext(this)返回结果为UIAbilityContext
      let documentPicker = new picker.DocumentViewPicker(context);
      let documentSelectOptions = new picker.DocumentSelectOptions();
      documentPicker.select(documentSelectOptions).then((documentSelectResult)=>{
        if(documentSelectResult.length > 0){
          this.xComponentContext?.sendRequestResult(parseInt(params), true, documentSelectResult[0], 0)
        }
      })
    }
  }
  checkDisplayParameters(){
    let displayClass: display.Display | null = null;
    try {
      displayClass = display.getDefaultDisplaySync();
      if(this.xComponentContext){
        this.xComponentContext.setDisplayParameters(displayClass?.width, displayClass?.height, displayClass?.densityDPI, displayClass?.refreshRate)
      }
      displayClass.getCutoutInfo()

    } catch (exception) {
      console.error('Failed to obtain the default display object. Code: ' + JSON.stringify(exception));
    }
  }
  onPageShow(): void {
    this.checkDisplayParameters()
    this.changeOrientation("0");
  }

  onInit(){
    if(this.xComponentContext){
      this.xComponentContext.onPostCommand((c,p)=>{ this.processCommand(c,p) })
      this.checkDisplayParameters();
    }
  }
  private onPortrait(result: mediaquery.MediaQueryResult){
    console.log("xxxx", result.matches, result.media)
  }
  private changeOrientation(rotString: string | undefined) {
    let ori = window.Orientation.AUTO_ROTATION;
    switch ( parseInt(rotString|| "0")){
      case 0:
        ori = window.Orientation.AUTO_ROTATION;
        break;
      case 1:
        ori = window.Orientation.LANDSCAPE;
        break;
      case 2:
        ori = window.Orientation.PORTRAIT;
        break;
      case 3:
        ori = window.Orientation.LANDSCAPE_INVERTED;
        break;
      case 4:
        ori = window.Orientation.PORTRAIT_INVERTED;
        break;
      case 5:
        ori = window.Orientation.AUTO_ROTATION_LANDSCAPE;
        break;
    }
    // 获取UIAbility实例的上下文信息
    let context:common.UIAbilityContext = getContext(this) as common.UIAbilityContext;
    // 调用该接口手动改变设备横竖屏状态
    window.getLastWindow(context).then((lastWindow) => {
      lastWindow.setPreferredOrientation(ori)
    });
  }

  build() {
    Stack({alignContent: Alignment.Center}) {
      XComponent({
        id: 'xcomponentId',
        type: 'surface',
        libraryname: 'entry',
      }).onLoad((xComponentContext?: object | NativeApi) => {
        if (xComponentContext) {
          this.xComponentContext = xComponentContext as NativeApi;
          this.onInit();
        }
      })
      .backgroundColor(Color.Black)
      .width('100%')
      .height('100%')
    }
    .height('100%')
    .height('100%')
    .backgroundColor(Color.Black)
    .expandSafeArea([SafeAreaType.SYSTEM], [SafeAreaEdge.BOTTOM, SafeAreaEdge.TOP])
  }
}
