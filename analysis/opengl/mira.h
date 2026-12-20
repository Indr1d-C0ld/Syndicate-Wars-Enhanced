// SPDX-License-Identifier: GPL-2.0-or-later
// Atlas offsets relative to the first locomotion pose. Each group of
// eight views refers to the same point in animation time.
enum { CROSS_BASE=5928, LIFT_BASE=CROSS_BASE+6*576, RECOIL_BASE=LIFT_BASE+2*576,
       ROTOR_BASE=RECOIL_BASE+9*64, SERVICE_BASE=ROTOR_BASE+512,
       SPRINT_BASE=SERVICE_BASE+9*96, STRAFE_BASE=SPRINT_BASE+9*384,
       AIM_COUNT=STRAFE_BASE+9*576, LAST_BATCH=42 };
enum { AIM_UZI, AIM_MINI, AIM_RAP, AIM_RIFLE, AIM_FIRE, AIM_LASER, AIM_BEAM, AIM_ELECTRIC, AIM_Q };
typedef struct {int grip,period;float mass,pull,rise,curve[8];} GunMotion;
// Recovery samples in 1/256 turns. Pull and rise are rig-space amplitudes.
static const GunMotion responses[]={
    {1, 80,.14,3.3,.28,{.62,1,.70,.38,.10,-.06,-.03,0}},
    {2,112,.92,4.2,.08,{.38,.83,1,.82,.59,.30,.12,0}},
    {2,144,.84,6.8,.14,{.69,1,.88,.62,.27,-.04,-.07,0}},
    {2,156,.72,7.3,.18,{.89,1,.71,.39,.09,-.09,-.04,0}},
    {2,104,.82,2.1,.05,{.24,.64,.96,1,.75,.44,.17,0}},
    {3, 80,.32,1.9,.09,{.71,1,.55,.21,.03,-.05,-.02,0}},
    {3, 96,.48,2.6,.06,{.48,.93,1,.76,.44,.17,.04,0}},
    {3,112,.55,3.1,.10,{.92,.52,1,.45,.58,.21,.07,0}},
    {3,160,.98,7.0,.17,{.61,1,.94,.68,.38,.07,-.04,0}}
};
