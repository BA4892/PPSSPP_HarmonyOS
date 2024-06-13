import { hilog } from '@kit.PerformanceAnalysisKit';


@Entry
@Component
struct Index {
  @State message: string = 'Hello World';
  private xComponentContext: Record<string, (i:number,s:number) => void> = {};
  build() {
    Row() {
      Column() {
        XComponent({
          id: 'xcomponentId',
          type: 'surface',
          libraryname: 'entry'
        }).onLoad((xComponentContext?: object | Record<string, () => void>) => {
          if (xComponentContext) {
            this.xComponentContext = xComponentContext as Record<string, () => void>;
          }
        })
          .margin({ bottom: 20 })
          .width(360)
          .height(360)
        Text(this.message)
          .fontSize(50)
          .fontWeight(FontWeight.Bold)
          .onClick(() => {
            if (this.xComponentContext) {
              this.xComponentContext.add(1,2 );
            }
            hilog.info(0x0000, 'testTag', 'Test NAPI 2 + 3 = %{public}d');
          })
      }
      .width('100%')
    }
    .height('100%')
  }
}
