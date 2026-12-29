import { useCallback, useState } from 'react';
import { SearchDrawerMode } from '../types/music';

export const useSearchDrawer = () => {
  const [isOpen, setIsOpen] = useState(true);
  const [mode, setMode] = useState<SearchDrawerMode>('online');

  const toggleOpen = useCallback(() => {
    setIsOpen((prev) => !prev);
  }, []);

  const openWithMode = useCallback((nextMode: SearchDrawerMode) => {
    setMode(nextMode);
    setIsOpen(true);
  }, []);

  const close = useCallback(() => {
    setIsOpen(false);
  }, []);

  const switchMode = useCallback((nextMode: SearchDrawerMode) => {
    setMode(nextMode);
  }, []);

  return {
    isOpen,
    mode,
    toggleOpen,
    openWithMode,
    close,
    switchMode,
  };
};
