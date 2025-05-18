
export interface NativeApi{
  add: (a: number, b: number) => number;
  onPostCommand:(cal:(c: string, p: string )=>void) => void;
  sendRequestResult:(seqID: number, result: boolean, value: string, iValue: number) => void;
  setDisplayParameters:(display_xres: number , display_yres: number,dpi:number , refreshRate: number) =>void;
  backbufferResize:(bufferWidth: number, bufferHeight: boolean , format:number ) =>void;
  keyDown:(deviceId: number, key:number, isRepeat:boolean)=>boolean
  keyUp:(deviceId: number, key:number ) => boolean
  queryConfig:(queryName:string) =>string;
  isAtTopLevel:() =>boolean;
}