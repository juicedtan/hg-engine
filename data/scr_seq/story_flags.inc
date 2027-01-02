// custom: flags that the original game does not use
.equ FLAG_GOT_GS_BALL,    2613
.equ FLAG_CAUGHT_CELEBI,  2614
.equ FLAG_GOT_FLUTE,      2615
.equ FLAG_CAUGHT_ARCEUS,  2616
.equ FLAG_CHOSE_DIALGA,   2617
.equ FLAG_CHOSE_PALKIA,   2618
.equ FLAG_CHOSE_GIRATINA, 2619
.equ FLAG_BEAT_DIALGA,     2622
.equ FLAG_BEAT_PALKIA,     2623
.equ FLAG_BEAT_GIRATINA,   2624
.equ FLAG_DRAGON_TRIAL,    2625 // only during the battle: it can not be caught (src/battle/other_battle_calculators.c)
// 2626: Juice called about the Safari Zone Gate (src/route_weather.c)
.equ FLAG_GOT_MEGA_RING,   2627
// 2620 and 2621: Juice called about the GS Ball and the flute (src/route_weather.c)
.equ FLAG_BEAT_JUICE_LEAGUE, 2628 // he waits in front of the Pokemon League until then
// 2629: Juice called about Jirachi (src/field/mega_ring.c)
.equ FLAG_DAILY_JIRACHI_GONE, 2768 // the game clears it at midnight
