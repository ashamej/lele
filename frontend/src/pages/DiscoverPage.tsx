import React from 'react';
import { ArrowRight, KeyRound, Search } from 'lucide-react';
import { APP_COPY, DISCOVER_KEYWORDS, ONLINE_PROVIDERS } from '../data/mockData';
import { AuthState, ProviderKey } from '../types/music';

export interface DiscoverPageProps {
  readonly auth: AuthState;
  readonly activeProvider: ProviderKey;
  readonly onQuickSearchOnline: (keyword: string, provider?: ProviderKey) => void;
  readonly onOpenDrawerOnline: () => void;
  readonly onOpenAuthModal: (provider: ProviderKey) => void;
}

export const DiscoverPage: React.FC<DiscoverPageProps> = ({
  auth,
  activeProvider,
  onQuickSearchOnline,
  onOpenDrawerOnline,
  onOpenAuthModal,
}) => {
  return (
    <div className="space-y-6 pb-32">
      {/* 撞色探索主卡 */}
      <section className="relative overflow-hidden rounded-[24px] border border-line bg-primary p-7 text-on-primary shadow-card sm:p-8 dark:border-line">
        <div className="pointer-events-none absolute -bottom-14 -right-10 h-52 w-52 rounded-full bg-clash" />
        <div className="pointer-events-none absolute right-28 top-6 h-12 w-12 rounded-2xl bg-highlight rotate-12" />
        <div className="relative max-w-xl">
          <span className="inline-flex rounded-full bg-surface/20 px-3 py-1 text-xs font-bold">
            三平台原生音源直连
          </span>
          <h2 className="mt-3 font-display text-3xl font-extrabold tracking-tight">
            {APP_COPY.discoverTitle}
          </h2>
          <p className="mt-2.5 text-sm leading-relaxed opacity-90">
            {APP_COPY.discoverDesc}
          </p>
          <button
            type="button"
            onClick={onOpenDrawerOnline}
            className="mt-6 inline-flex items-center gap-2 rounded-control bg-surface px-5 py-2.5 text-sm font-bold text-ink shadow-card transition-transform hover:-translate-y-0.5 active:scale-95 dark:bg-surface dark:text-ink"
          >
            <Search className="h-4 w-4 text-clash" />
            打开右侧在线搜索抽屉
            <ArrowRight className="h-4 w-4" />
          </button>
        </div>
      </section>

      {/* 三平台状态卡片 */}
      <section>
        <h3 className="mb-3 font-display text-lg font-bold text-ink dark:text-ink">已接入在线音源</h3>
        <div className="grid grid-cols-1 gap-4 md:grid-cols-3">
          {ONLINE_PROVIDERS.map((p) => {
            const loggedIn = auth[p.key];
            const isSelected = activeProvider === p.key;
            return (
              <div
                key={p.key}
                className={`flex flex-col justify-between rounded-card border bg-surface p-5 shadow-card transition-all duration-200 hover:-translate-y-0.5 dark:bg-surface ${
                  isSelected ? 'border-clash' : 'border-line dark:border-line'
                }`}
              >
                <div>
                  <div className="flex items-center justify-between gap-2">
                    <span className="font-display text-base font-bold text-ink dark:text-ink">{p.name}</span>
                    <span
                      className={`inline-flex items-center gap-1.5 rounded-full px-2.5 py-0.5 text-[11px] font-semibold ${
                        loggedIn
                          ? 'bg-primary-soft text-primary dark:bg-primary-soft dark:text-primary'
                          : 'bg-surface-alt text-muted dark:bg-surface-alt dark:text-muted'
                      }`}
                    >
                      <span className={`h-1.5 w-1.5 rounded-full ${loggedIn ? 'bg-primary' : 'bg-highlight'}`} />
                      {loggedIn ? '已就绪' : '待登录'}
                    </span>
                  </div>
                  <p className="mt-2 text-xs leading-relaxed text-muted dark:text-muted">{p.note}</p>
                </div>

                <div className="mt-4 flex items-center gap-2">
                  <button
                    type="button"
                    onClick={() => onQuickSearchOnline('晴天', p.key)}
                    className="flex-1 rounded-control bg-surface-alt px-3 py-2 text-xs font-semibold text-ink transition-colors hover:bg-primary hover:text-on-primary dark:bg-surface-alt dark:text-ink"
                  >
                    搜一首试试
                  </button>
                  <button
                    type="button"
                    onClick={() => onOpenAuthModal(p.key)}
                    className="inline-flex items-center justify-center rounded-control border border-line p-2 text-muted hover:border-clash hover:text-clash dark:border-line dark:text-muted"
                    title="管理账号登录"
                  >
                    <KeyRound className="h-4 w-4" />
                  </button>
                </div>
              </div>
            );
          })}
        </div>
      </section>

      {/* 快捷搜索主题卡片（非对称双列网格） */}
      <section>
        <h3 className="mb-3 font-display text-lg font-bold text-ink dark:text-ink">快速检索灵感</h3>
        <div className="grid grid-cols-1 gap-3 sm:grid-cols-2 lg:grid-cols-3">
          {DISCOVER_KEYWORDS.map((item, idx) => (
            <button
              key={item.query}
              type="button"
              onClick={() => onQuickSearchOnline(item.query)}
              className="group flex items-center justify-between rounded-card border border-line bg-surface p-4 text-left shadow-card transition-all duration-200 ease-spring hover:-translate-y-0.5 hover:border-clash dark:border-line dark:bg-surface"
            >
              <div>
                <span
                  className={`inline-block rounded-full px-2 py-0.5 text-[10px] font-bold ${
                    idx % 2 === 0
                      ? 'bg-primary-soft text-primary dark:bg-primary-soft dark:text-primary'
                      : 'bg-clash-soft text-clash dark:bg-clash-soft dark:text-clash'
                  }`}
                >
                  {item.tag}
                </span>
                <div className="mt-2 font-display text-base font-bold text-ink dark:text-ink">
                  {item.label}
                </div>
                <div className="mt-0.5 text-xs text-muted dark:text-muted">关键词：{item.query}</div>
              </div>
              <ArrowRight className="h-4 w-4 text-muted transition-transform duration-200 group-hover:translate-x-1 group-hover:text-clash" />
            </button>
          ))}
        </div>
      </section>
    </div>
  );
};

export default DiscoverPage;
