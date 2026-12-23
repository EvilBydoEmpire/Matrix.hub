#pragma once
#include <stdint.h>
#include "PatternflowPack.h"

// Stable pattern IDs: a native engine ID, or 16 + a collection variant. Settings
// key on them, so retired IDs stay reserved.
constexpr int PATTERN_ID_COUNT=16+PATTERNFLOW_PATTERN_COUNT;
constexpr int patternId(int engine,int variant){return engine==16?16+variant:engine;}
constexpr int patternEngine(int id){return id<16?id:16;}
constexpr int patternVariant(int id){return id<16?0:id-16;}

// Every pattern by stable ID in gallery order, from chill to chaotic as it plays
// at its defaults. The library, the thumbnails and cycling follow it.
constexpr uint8_t GALLERY[]={
 91,89,92,90,85,88,84,86,29,59,80,87,66,14,83,82,67,47,
 68,35,31,69,79,0,11,52,54,81,74,34,71,64,28,25,30,26,
 20,58,65,17,32,51,61,6,27,38,41,5,37,9,19,24,23,22,
 18,70,7,39,3,78,62,21,75,76,16,77,1,49,63,12,45};
constexpr int GALLERY_PATTERN_COUNT=sizeof GALLERY;
// Where a pattern stands in the gallery, or -1.
inline int galleryIndex(int id){
 for(int i=0;i<GALLERY_PATTERN_COUNT;i++)if(GALLERY[i]==id)return i;
 return -1;
}

// Whether the gallery offers an engine or a collection variant.
inline bool isAvailableEngine(int id){return id==16||(id<16&&galleryIndex(id)>=0);}
inline bool isAvailableVariant(int variant){return variant>=0&&variant<PATTERNFLOW_PATTERN_COUNT&&galleryIndex(patternId(16,variant))>=0;}

// Flashing patterns play only when picked: cycling and boot skip them.
constexpr bool isFlashingVariant(int variant){return variant>=65&&variant<=67;}
// Ripples and the lamp patterns keep their time in bounded state, so they play
// on without the hourly restart that keeps other pattern clocks precise.
constexpr bool playsContinuously(int variant){return variant==48||(variant>=68&&variant<=76);}
// The gallery index cycling plays after index.
inline int nextCycledIndex(int index){
 do index=(index+1)%GALLERY_PATTERN_COUNT;
 while(isFlashingVariant(patternVariant(GALLERY[index])));
 return index;
}
