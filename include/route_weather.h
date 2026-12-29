#ifndef HG_ENGINE_ROUTE_WEATHER_H
#define HG_ENGINE_ROUTE_WEATHER_H

#include "types.h"

#include "script.h"

// custom: random weather on the routes (src/route_weather.c)

// the numbers the maps use. 3 and 6 look like 1 and 5 in the original game, and no map has 2, 3, 4, 6, 7 or 9
#define MAP_WEATHER_CLEAR 0
#define MAP_WEATHER_RAIN  1
#define MAP_WEATHER_METEOR 2 // was a second kind of rain
#define MAP_WEATHER_STORM 3 // rain with lightning
#define MAP_WEATHER_ASH   4 // was a second kind of snow
#define MAP_WEATHER_SNOW  6
#define MAP_WEATHER_SAND  7
#define MAP_WEATHER_DUST  8
#define MAP_WEATHER_FOG   9

enum { ROLL_RAIN, ROLL_STORM, ROLL_FOG, ROLL_ASH, ROLL_SNOW, ROLL_SAND, ROLL_METEOR, ROLL_MAX };

u32 LONG_CALL RouteWeather_GetCurrentRoll(FieldSystem *fieldSystem);
BOOL LONG_CALL RouteWeather_IsTest(void);

#endif // HG_ENGINE_ROUTE_WEATHER_H
