import { useCallback, useEffect, useRef, useState } from 'react';
import { musicApi } from '../services/api';
import { AuthState, ProviderKey, Track } from '../types/music';

export const useOnlineSearch = (onToast: (msg: string) => void) => {
  const [provider, setProvider] = useState<ProviderKey>('netease');
  const [query, setQuery] = useState('');
  const [results, setResults] = useState<readonly Track[]>([]);
  const [searching, setSearching] = useState(false);
  const [error, setError] = useState<string | null>(null);
  const [hasSearched, setHasSearched] = useState(false);
  const [auth, setAuth] = useState<AuthState>({ netease: false, qq: false, kuwo: true });
  const [loginMessage, setLoginMessage] = useState<string | null>(null);
  const [loginPending, setLoginPending] = useState(false);
  const pollRef = useRef<number | null>(null);
  const seqRef = useRef(0);

  const refreshAuth = useCallback(async () => {
    try {
      const state = await musicApi.getAuth();
      setAuth(state);
    } catch {
      // ignore initial auth read failure
    }
  }, []);

  const search = useCallback(
    async (kw?: string, targetProvider?: ProviderKey) => {
      const activeKeyword = (kw ?? query).trim();
      const activeProvider = targetProvider ?? provider;
      if (targetProvider) setProvider(targetProvider);
      if (kw !== undefined) setQuery(kw);

      if (!activeKeyword) {
        setResults([]);
        setError(null);
        setHasSearched(false);
        return;
      }

      const seq = ++seqRef.current;
      setSearching(true);
      setError(null);
      setHasSearched(true);

      try {
        const res = await musicApi.searchOnline(activeProvider, activeKeyword, 25);
        if (seq !== seqRef.current) return;
        setResults(res.tracks ?? []);
      } catch (err) {
        if (seq !== seqRef.current) return;
        setResults([]);
        setError(err instanceof Error ? err.message : '在线搜索失败');
      } finally {
        if (seq === seqRef.current) setSearching(false);
      }
    },
    [provider, query],
  );

  const switchProvider = useCallback(
    (next: ProviderKey) => {
      setProvider(next);
      if (query.trim()) {
        void search(query, next);
      }
    },
    [query, search],
  );

  const clearPoll = useCallback(() => {
    if (pollRef.current !== null) {
      window.clearInterval(pollRef.current);
      pollRef.current = null;
    }
  }, []);

  useEffect(() => clearPoll, [clearPoll]);

  const startWebLogin = useCallback(
    async (target: ProviderKey) => {
      clearPoll();
      setLoginPending(true);
      setLoginMessage('正在呼起 Edge 浏览器网页登录…');
      try {
        const res = await musicApi.startWebLogin(target);
        setLoginMessage(res.message);
        pollRef.current = window.setInterval(async () => {
          try {
            const st = await musicApi.getLoginStatus();
            setAuth({ netease: st.netease, qq: st.qq, kuwo: st.kuwo });
            setLoginMessage(st.message);
            if (st.status === 'succeeded' || st.status === 'failed') {
              clearPoll();
              setLoginPending(false);
              onToast(st.message);
            }
          } catch {
            clearPoll();
            setLoginPending(false);
          }
        }, 1800);
      } catch (err) {
        setLoginPending(false);
        const msg = err instanceof Error ? err.message : '打开登录窗口失败';
        setLoginMessage(msg);
        onToast(msg);
      }
    },
    [clearPoll, onToast],
  );

  const saveCookie = useCallback(
    async (target: ProviderKey, cookie: string) => {
      try {
        const nextAuth = await musicApi.saveCookie(target, cookie);
        setAuth(nextAuth);
        onToast('已保存平台 Cookie 凭证');
        return true;
      } catch (err) {
        onToast(err instanceof Error ? err.message : '保存 Cookie 失败');
        return false;
      }
    },
    [onToast],
  );

  const logout = useCallback(
    async (target: ProviderKey) => {
      try {
        const nextAuth = await musicApi.logoutProvider(target);
        setAuth(nextAuth);
        onToast('已退出登录');
      } catch (err) {
        onToast(err instanceof Error ? err.message : '退出失败');
      }
    },
    [onToast],
  );

  return {
    provider,
    query,
    setQuery,
    results,
    searching,
    error,
    hasSearched,
    auth,
    loginMessage,
    loginPending,
    refreshAuth,
    search,
    switchProvider,
    startWebLogin,
    saveCookie,
    logout,
  };
};
