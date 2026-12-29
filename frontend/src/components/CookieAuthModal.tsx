import React, { useState } from 'react';
import { ExternalLink, LogOut, X } from 'lucide-react';
import { ONLINE_PROVIDERS } from '../data/mockData';
import { AuthState, ProviderKey } from '../types/music';

export interface CookieAuthModalProps {
  readonly isOpen: boolean;
  readonly provider: ProviderKey;
  readonly auth: AuthState;
  readonly loginPending: boolean;
  readonly loginMessage: string | null;
  readonly onClose: () => void;
  readonly onStartWebLogin: (provider: ProviderKey) => void;
  readonly onSaveCookie: (provider: ProviderKey, cookie: string) => Promise<boolean>;
  readonly onLogout: (provider: ProviderKey) => void;
}

export const CookieAuthModal: React.FC<CookieAuthModalProps> = ({
  isOpen,
  provider,
  auth,
  loginPending,
  loginMessage,
  onClose,
  onStartWebLogin,
  onSaveCookie,
  onLogout,
}) => {
  const [cookieText, setCookieText] = useState('');
  const meta = ONLINE_PROVIDERS.find((p) => p.key === provider) ?? ONLINE_PROVIDERS[0];
  const loggedIn = auth[provider];

  if (!isOpen) return null;

  return (
    <div className="fixed inset-0 z-50 flex items-center justify-center bg-ink/40 p-4 backdrop-blur-sm">
      <div className="w-full max-w-md rounded-card border border-line bg-surface p-6 shadow-dock dark:border-line dark:bg-surface">
        <div className="mb-4 flex items-center justify-between">
          <h3 className="font-display text-xl font-bold text-ink dark:text-ink">
            {meta.name}账号凭证
          </h3>
          <button
            type="button"
            onClick={onClose}
            className="rounded-full p-1.5 text-muted hover:bg-surface-alt hover:text-ink dark:text-muted"
          >
            <X className="h-4 w-4" />
          </button>
        </div>

        <p className="mb-4 text-xs leading-relaxed text-muted dark:text-muted">{meta.note}</p>

        <div className="mb-4 flex items-center justify-between rounded-control border border-line bg-surface-alt px-4 py-3 dark:border-line dark:bg-surface-alt">
          <span className="flex items-center gap-2 text-sm font-semibold text-ink dark:text-ink">
            <span className={`h-2.5 w-2.5 rounded-full ${loggedIn ? 'bg-primary' : 'bg-highlight'}`} />
            {loggedIn ? '当前已就绪' : '尚未登录'}
          </span>
          {meta.supportsWebLogin && loggedIn && (
            <button
              type="button"
              onClick={() => onLogout(provider)}
              className="inline-flex items-center gap-1 text-xs font-semibold text-clash hover:underline"
            >
              <LogOut className="h-3.5 w-3.5" />
              退出登录
            </button>
          )}
        </div>

        {meta.supportsWebLogin && (
          <div className="space-y-4">
            <button
              type="button"
              disabled={loginPending}
              onClick={() => onStartWebLogin(provider)}
              className="flex w-full items-center justify-center gap-2 rounded-control bg-primary px-4 py-2.5 text-sm font-bold text-on-primary shadow-card transition-transform active:scale-95 disabled:opacity-60"
            >
              <ExternalLink className="h-4 w-4" />
              {loginPending ? '等待浏览器完成登录…' : '呼起 Edge 网页一键登录'}
            </button>

            {loginMessage && (
              <div className="rounded-control bg-primary-soft px-3.5 py-2 text-xs text-primary dark:bg-primary-soft dark:text-primary">
                {loginMessage}
              </div>
            )}

            <div className="border-t border-line pt-4 dark:border-line">
              <label className="mb-1.5 block text-xs font-semibold text-muted dark:text-muted">
                或手动粘贴 Cookie 凭证
              </label>
              <textarea
                rows={3}
                value={cookieText}
                onChange={(e) => setCookieText(e.target.value)}
                placeholder="粘贴浏览器抓包得到的 Cookie 字符串…"
                className="w-full resize-none rounded-control border border-line bg-surface-alt px-3 py-2 text-xs text-ink focus:border-primary focus:outline-none dark:border-line dark:bg-surface-alt dark:text-ink"
              />
              <button
                type="button"
                disabled={!cookieText.trim()}
                onClick={async () => {
                  const ok = await onSaveCookie(provider, cookieText.trim());
                  if (ok) {
                    setCookieText('');
                    onClose();
                  }
                }}
                className="mt-2 w-full rounded-control border border-line bg-surface px-4 py-2 text-xs font-bold text-ink hover:bg-surface-alt disabled:opacity-40 dark:border-line dark:bg-surface dark:text-ink"
              >
                保存 Cookie
              </button>
            </div>
          </div>
        )}
      </div>
    </div>
  );
};

export default CookieAuthModal;
