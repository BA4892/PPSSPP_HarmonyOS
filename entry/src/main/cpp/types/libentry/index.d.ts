export const add: (a: number, b: number) => number;
// 初始化函数声明
export const init: (model: string, deviceType: number, languageRegion: string, apkPath: string, dataDir: string, externalStorageDir: string, extFilesDir: string, nativeLibDir: string, additionalStorageDirs: string, cacheDir: string, shortcutParam: string, androidVersion: number, board: string) => void;

// 计算所需后备缓冲区尺寸函数声明
export const computeDesiredBackbufferDimensions: () => void;

// 获取所需后备缓冲区宽度函数声明
export const getDesiredBackbufferWidth: () => number;

// 获取所需后备缓冲区高度函数声明
export const getDesiredBackbufferHeight: () => number;

// 设置显示参数函数声明
export const setDisplayParameters: (display_xres: number, display_yres: number, dpi: number, refreshRate: number) => void;

// 后备缓冲区调整大小函数声明
export const backbufferResize: (bufferWidth: number, bufferHeight: number, format: number) => void;

// 判断是否为横屏函数声明
export const isLandscape: () => boolean;