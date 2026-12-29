import { PaletteKey, PlayMode, ProviderKey } from '../types/music';

export interface PaletteMeta {
  readonly key: PaletteKey;
  readonly name: string;
  readonly shortName: string;
  readonly description: string;
  readonly lightPrimary: string;
  readonly lightClash: string;
  readonly darkPrimary: string;
  readonly darkClash: string;
}

export const PALETTE_OPTIONS: readonly PaletteMeta[] = [
  {
    key: 'mint',
    name: '薄荷瓷白 × 珊瑚柿红',
    shortName: '薄荷柿红',
    description: '清透薄荷青撞上鲜活珊瑚柿红',
    lightPrimary: '#0EA58A',
    lightClash: '#FF5A36',
    darkPrimary: '#2DD4BF',
    darkClash: '#FF6B4A',
  },
  {
    key: 'ultramarine',
    name: '奶霜米白 × 群青青柠',
    shortName: '群青青柠',
    description: '温暖奶霜底撞上群青蓝与鲜榨青柠',
    lightPrimary: '#2552E8',
    lightClash: '#A8CE16',
    darkPrimary: '#5C82FF',
    darkClash: '#D4F542',
  },
  {
    key: 'seasalt',
    name: '海盐冰蓝 × 蜜桃杏橙',
    shortName: '海盐蜜桃',
    description: '冰川海盐蓝撞上清爽蜜桃杏橙',
    lightPrimary: '#0284C7',
    lightClash: '#FF6E40',
    darkPrimary: '#38BDF8',
    darkClash: '#FF865E',
  },
];

export interface ProviderMeta {
  readonly key: ProviderKey;
  readonly name: string;
  readonly shortName: string;
  readonly note: string;
  readonly supportsWebLogin: boolean;
}

export const ONLINE_PROVIDERS: readonly ProviderMeta[] = [
  {
    key: 'netease',
    name: '网易云音乐',
    shortName: '网易云',
    note: '支持公开试听与歌词，登录后解锁会员音质接口',
    supportsWebLogin: true,
  },
  {
    key: 'kuwo',
    name: '酷我音乐',
    shortName: '酷我',
    note: '公开接口免登录直连搜索与试听',
    supportsWebLogin: false,
  },
  {
    key: 'qq',
    name: 'QQ 音乐',
    shortName: 'QQ 音乐',
    note: '搜索免登录，播放地址与多数歌词需登录凭证',
    supportsWebLogin: true,
  },
];

export const DISCOVER_KEYWORDS: readonly {
  readonly label: string;
  readonly query: string;
  readonly tag: string;
}[] = [
  { label: 'City Pop 夜行', query: 'Plastic Love', tag: '复古都市' },
  { label: '华语晴天旋律', query: '周杰伦 晴天', tag: '经典华语' },
  { label: '日系氛围电音', query: 'YOASOBI', tag: '人气热门' },
  { label: '轻音乐专注', query: '坂本龙一', tag: '纯音精选' },
  { label: '独立民谣风', query: '陈粒', tag: '午后松弛' },
  { label: '治愈女声', query: '孙燕姿', tag: '温暖声线' },
];

export const PLAYLIST_ACCENT_CHOICES: readonly string[] = [
  '#0EA58A',
  '#FF5A36',
  '#2552E8',
  '#A8CE16',
  '#0284C7',
  '#F4C430',
];

export const PLAY_MODE_LABELS: Record<PlayMode, string> = {
  sequential: '顺序播放',
  loopAll: '列表循环',
  repeatOne: '单曲循环',
  shuffle: '随机播放',
};

export const APP_COPY = {
  brandName: 'Lele Pulse',
  brandSubtitle: '乐乐声场',
  localLibraryTitle: '本地曲库',
  localLibraryDesc: '无损本地音频解析，内嵌专辑封面与同名 .lrc 歌词自动匹配，所有数据持久化保存在本机。',
  discoverTitle: '在线发现',
  discoverDesc: '直连 D:\\IT\\music 原生 Qt 音源后端，一键联动右侧抽屉搜索网易云、酷我与 QQ 音乐。',
  favoritesId: 'favorites',
  recentId: 'recent',
  emptyLibraryTitle: '曲库还是空的',
  emptyLibraryHint: '点击上方导入文件夹或音频文件，支持 MP3 / FLAC / WAV / M4A / AAC / OGG / OPUS。',
  shortcutHint: '快捷键：Space 播放/暂停 · Ctrl+K 打开侧边搜索抽屉 · 左右方向键快退/快进',
} as const;

export const formatDurationMs = (ms: number): string => {
  if (!Number.isFinite(ms) || ms <= 0) return '00:00';
  const totalSec = Math.floor(ms / 1000);
  const hours = Math.floor(totalSec / 3600);
  const mins = Math.floor((totalSec % 3600) / 60);
  const secs = totalSec % 60;
  const pad = (n: number) => String(n).padStart(2, '0');
  return hours > 0 ? `${hours}:${pad(mins)}:${pad(secs)}` : `${pad(mins)}:${pad(secs)}`;
};

export const formatTotalHours = (totalSec: number): string => {
  if (!Number.isFinite(totalSec) || totalSec <= 0) return '00:00';
  const hours = Math.floor(totalSec / 3600);
  const mins = Math.floor((totalSec % 3600) / 60);
  const secs = totalSec % 60;
  const pad = (n: number) => String(n).padStart(2, '0');
  return hours > 0 ? `${pad(hours)}:${pad(mins)}:${pad(secs)}` : `${pad(mins)}:${pad(secs)}`;
};

export const sourceBadgeLabel = (sourceType: 'local' | 'online', providerKey: string, filePath: string): string => {
  if (sourceType === 'online') {
    if (providerKey === 'netease') return '网易云';
    if (providerKey === 'qq') return 'QQ 音乐';
    if (providerKey === 'kuwo') return '酷我';
    return '在线';
  }
  const dot = filePath.lastIndexOf('.');
  if (dot >= 0 && dot < filePath.length - 1) {
    return filePath.slice(dot + 1).toUpperCase().slice(0, 5);
  }
  return '本地';
};
