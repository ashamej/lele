#pragma once

#include <QString>

// 各家平台返回的搜索结果统一成这个结构，界面层不区分平台。
struct OnlineSong
{
    QString id;          // 平台内部编号（网易云数字 id / QQ songmid / 酷我数字 rid）
    QString title;
    QString artist;
    QString album;
    QString coverUrl;    // 在线专辑封面地址（可为空）
    int durationSec = 0; // 秒，拿不到就 0
};
