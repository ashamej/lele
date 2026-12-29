import React, { useEffect, useState } from 'react';
import { X } from 'lucide-react';
import { PLAYLIST_ACCENT_CHOICES } from '../data/mockData';
import { Playlist } from '../types/music';

export interface PlaylistModalProps {
  readonly isOpen: boolean;
  readonly editingPlaylist?: Playlist | null;
  readonly onClose: () => void;
  readonly onSubmit: (name: string, description: string, accentColorHex: string) => Promise<void>;
}

export const PlaylistModal: React.FC<PlaylistModalProps> = ({
  isOpen,
  editingPlaylist,
  onClose,
  onSubmit,
}) => {
  const [name, setName] = useState('');
  const [description, setDescription] = useState('');
  const [accent, setAccent] = useState(PLAYLIST_ACCENT_CHOICES[0]);
  const [saving, setSaving] = useState(false);

  useEffect(() => {
    if (isOpen) {
      setName(editingPlaylist?.name ?? '');
      setDescription(editingPlaylist?.description ?? '');
      setAccent(editingPlaylist?.accentColorHex || PLAYLIST_ACCENT_CHOICES[0]);
    }
  }, [editingPlaylist, isOpen]);

  if (!isOpen) return null;

  const handleSave = async (e: React.FormEvent) => {
    e.preventDefault();
    if (!name.trim()) return;
    setSaving(true);
    try {
      await onSubmit(name.trim(), description.trim(), accent);
      onClose();
    } finally {
      setSaving(false);
    }
  };

  return (
    <div className="fixed inset-0 z-50 flex items-center justify-center bg-ink/40 p-4 backdrop-blur-sm">
      <div className="w-full max-w-md rounded-card border border-line bg-surface p-6 shadow-dock dark:border-line dark:bg-surface">
        <div className="mb-5 flex items-center justify-between">
          <h3 className="font-display text-xl font-bold text-ink dark:text-ink">
            {editingPlaylist ? '编辑歌单' : '新建撞色歌单'}
          </h3>
          <button
            type="button"
            onClick={onClose}
            className="rounded-full p-1.5 text-muted hover:bg-surface-alt hover:text-ink dark:text-muted dark:hover:bg-surface-alt dark:hover:text-ink"
          >
            <X className="h-4 w-4" />
          </button>
        </div>

        <form onSubmit={handleSave} className="space-y-4">
          <div>
            <label className="mb-1.5 block text-xs font-semibold text-muted dark:text-muted">歌单名称</label>
            <input
              type="text"
              required
              autoFocus
              value={name}
              onChange={(e) => setName(e.target.value)}
              placeholder="例如：深夜城市漫游"
              className="w-full rounded-control border border-line bg-surface-alt px-3.5 py-2.5 text-sm text-ink focus:border-primary focus:outline-none focus:ring-2 focus:ring-primary/20 dark:border-line dark:bg-surface-alt dark:text-ink"
            />
          </div>

          <div>
            <label className="mb-1.5 block text-xs font-semibold text-muted dark:text-muted">简介（可选）</label>
            <textarea
              rows={2}
              value={description}
              onChange={(e) => setDescription(e.target.value)}
              placeholder="写一句关于这个歌单的心情…"
              className="w-full resize-none rounded-control border border-line bg-surface-alt px-3.5 py-2.5 text-sm text-ink focus:border-primary focus:outline-none focus:ring-2 focus:ring-primary/20 dark:border-line dark:bg-surface-alt dark:text-ink"
            />
          </div>

          <div>
            <label className="mb-2 block text-xs font-semibold text-muted dark:text-muted">歌单标识色块</label>
            <div className="flex items-center gap-2.5">
              {PLAYLIST_ACCENT_CHOICES.map((hex) => (
                <button
                  key={hex}
                  type="button"
                  onClick={() => setAccent(hex)}
                  className={`h-8 w-8 rounded-xl transition-transform hover:scale-110 active:scale-95 ${
                    accent === hex ? 'ring-2 ring-ink ring-offset-2 ring-offset-surface dark:ring-ink dark:ring-offset-surface' : ''
                  }`}
                  style={{ backgroundColor: hex }}
                  aria-label={`选择色块 ${hex}`}
                />
              ))}
            </div>
          </div>

          <div className="flex justify-end gap-2 pt-2">
            <button
              type="button"
              onClick={onClose}
              className="rounded-control border border-line bg-surface px-4 py-2 text-sm font-medium text-ink hover:bg-surface-alt dark:border-line dark:bg-surface dark:text-ink"
            >
              取消
            </button>
            <button
              type="submit"
              disabled={saving || !name.trim()}
              className="rounded-control bg-primary px-5 py-2 text-sm font-bold text-on-primary shadow-card transition-transform active:scale-95 disabled:opacity-50"
            >
              {editingPlaylist ? '保存修改' : '立即创建'}
            </button>
          </div>
        </form>
      </div>
    </div>
  );
};

export default PlaylistModal;
