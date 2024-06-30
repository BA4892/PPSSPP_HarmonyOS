import { hilog } from '@kit.PerformanceAnalysisKit';

import picker from '@ohos.file.picker';
import common from '@ohos.app.ability.common'
import { display, mediaquery, promptAction, window } from '@kit.ArkUI';
import { NativeApi } from 'libentry.so'


class SizeManager extends XComponentController {
  onSurfaceCreated(surfaceId: string): void {
    console.log(`onSurfaceCreated surfaceId: ${surfaceId}`)
    const surfaceWidth = this.getXComponentSurfaceRect().surfaceWidth

    // const surfaceWidth = this.xComponentController.getXComponentSurfaceRect().surfaceWidth;
    // const surfaceHeight = this.xComponentController.getXComponentSurfaceRect().surfaceHeight;
    // this.xComponentContext.setDisplayParameters(surfaceWidth, surfaceHeight, displayClass?.densityDPI, displayClass?.refreshRate)
  }
  onSurfaceChanged(surfaceId: string, rect: SurfaceRect): void {
    console.log(`onSurfaceCreated surfaceId: ${surfaceId}`)
  }
  onSurfaceDestroyed(surfaceId: string): void {
  }
}
@Entry
@Component
struct Index {
  @State message: string = 'Hello World';
  private xComponentContext: NativeApi | undefined;
  private sizeManager: SizeManager = new SizeManager();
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
      this.xComponentContext.add(1,2 );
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
    Row() {
      Column() {
        XComponent({
          id: 'xcomponentId',
          type: 'surface',
          libraryname: 'entry',
          controller: this.sizeManager
        }).onLoad((xComponentContext?: object | NativeApi) => {
          if (xComponentContext) {
              this.xComponentContext = xComponentContext as NativeApi;
              this.onInit();
          }
        })
          .width('100%')
          .height('100%')
      }
      .width('100%')
    }
    .height('100%')
  }
}
