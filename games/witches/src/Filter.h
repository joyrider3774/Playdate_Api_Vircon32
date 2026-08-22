// Filter.h - フィルタ
//
#ifndef FILTER_H
#define FILTER_H

// フィルタ
//
#define kFilterBlack 0
#define kFilterNone 8
#define kFilterWhite 16
#define kFilterSize 17

// 外部参照関数
//
LCDColor FilterGetColor(int filter);

#endif
