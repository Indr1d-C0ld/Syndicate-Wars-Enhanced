"""Generate a GL-only copy. Avoid touching either upstream code or DOS builds."""
from pathlib import Path
import sys
src = Path(sys.argv[1]).read_text()
needle = '    speed_z = (p_person->Speed * p_person->VZ) >> 4;'
if src.count(needle) != 1:
    raise SystemExit('Punto di integrazione del movimento non riconosciuto')
start = '    hp1 = hp;\n\n    if (persons_have_truce'
end = '    if (p_thing->Health <= 0)\n    {\n        int prev_health;'
if src.count(start)!=1 or src.count(end)!=1:
    raise SystemExit('Punto di integrazione dei danni non riconosciuto')
src=src.replace(start,'    int prior_health = p_thing->Health;\n'+start)
src=src.replace(end,'''    if (p_thing->Health < prior_health) {
        extern void agent_impact(struct Thing *, int, int, int, int, int);
        extern void cyber_trauma(struct Thing *, int, int, int, int, int);
        cyber_trauma(p_thing, prior_health, type, vx, vy, vz);
        agent_impact(p_thing, prior_health, type, vx, vy, vz);
    }
''' + end)
Path(sys.argv[2]).write_text(src.replace(needle, needle + '''
    {
        extern void city_stride(struct Thing *, int *, int *);
        extern void cyber_stride(struct Thing *, int *, int *);
        cyber_stride(p_person, &speed_x, &speed_z);
        city_stride(p_person, &speed_x, &speed_z);
    }'''))

# Keep campaign data and gameplay extensions exclusive to the GL build.
def patch_once(src,old,new):
    if src.count(old)!=1:
        raise SystemExit('Punto di integrazione carriera non riconosciuto: '+old)
    return src.replace(old,new)

out=Path(sys.argv[2])
src=out.read_text()
for method,who,event in [('killed_person_add_to_stats','p_victim',0),('persuaded_person_add_to_stats','p_person',1)]:
    call=f'{method}({who}, open_brief);'
    src=patch_once(src,call,call+f'''
            extern void career_action(struct Thing *,struct Thing *,int);
            career_action(p_attacker,{who},{event});''')
hit='hp1 = mods_affect_hit_points(p_thing, type, hp);'
src=patch_once(src,hit,hit+'''
    extern short career_hit(struct Thing *,struct Thing *,short,ushort);
    hp1 = career_hit(p_attacker,p_thing,hp1,type);''')
cost='p_attacker->U.UPerson.Energy -= energy;'
src=patch_once(src,cost,"""extern ushort career_persuasion(struct Thing *,ushort);
    p_attacker->U.UPerson.Energy -= career_persuasion(p_attacker,energy);""")
hit_start=src.index("int thing_hit_by_bullet(struct Thing *p_thing")
place=src.index("    switch (p_thing->Type)",hit_start)
src=src[:place]+"""    extern short workshop_damage(struct Thing *,struct Thing *,short,ushort);
    hp = workshop_damage(p_attacker,p_thing,hp,type);
"""+src[place:]
# Empty tiles must return no contact. Otherwise the previous stack contents
# can stop a walker just as the planner advances to the next waypoint.
src=patch_once(src,'''    ThingIdx found;
    uint k;

    thing = get_mapwho_thing_index(tile_x, tile_z);''','''    ThingIdx found = 0;
    uint k;

    thing = get_mapwho_thing_index(tile_x, tile_z);''')
# A gap skips a single link, never the rest of the collision chain.
src=patch_once(src,'        word_1AA38E = cur_colv;', '''        extern int tactical_pass(struct Thing *, int, int, int, int);
        if (tactical_pass(p_person, p_cvl->Vect, p_cvl->Object, dx_half, dz_half))
            goto next_vect;
        word_1AA38E = cur_colv;''')
src=patch_once(src,'        set_thing_height_on_ground_mesh(p_person, x, z);','''        extern void tactical_crossed(struct Thing *, int, int);
        int prior_x=p_person->X,prior_z=p_person->Z;
        set_thing_height_on_ground_mesh(p_person, x, z);
        tactical_crossed(p_person,prior_x,prior_z);''')
# Share the native collision solver without charging stamina twice.
m=src.index('short person_move(struct Thing *p_person)\n{')
n=src.index('    p_person->Flag2 &= ~TgF2_Unkn0100;',m)
end=src.index('\n}',n)+2
decl=src[src.index('    int x, y, z;',m):src.index('    word_1AA390 = 0;',m)]
src=src[:m]+'''short tactical_displace(struct Thing *p_person, int speed_x, int speed_z)
{
'''+decl+'    word_1AA390 = 0;\n'+src[n:end]+'\n\n'+src[m:n].replace(decl,'')+'''    return tactical_displace(p_person, speed_x, speed_z);
}'''+src[end:]
out.write_text(src)
p=Path(sys.argv[1]).with_name('player.c').read_text()
p=patch_once(p,'remove_agent(plagent);','remove_agent(plagent - nremoved);')
out.with_name('melchior-player.c').write_text(p)

# Patch the GL-only discharge paths, never the global weapon definitions.
w=Path(sys.argv[1]).with_name("weapon.c").read_text()
w=patch_once(w,'void init_fire_weapon(struct Thing *p_person)', '''extern int workshop_blocked(struct Thing *, int);
void init_fire_weapon(struct Thing *p_person)''')
w=patch_once(w,'''                process_weapon_recoil(p_person);
                init_fire_weapon(p_person);''','''                if (workshop_blocked(p_person,wtype)) {
                    process_weapon_wind_down(p_person);
                    return;
                }
                process_weapon_recoil(p_person);
                init_fire_weapon(p_person);''')
w=patch_once(w,'        process_wielded_weapon(p_person);',"""        extern int tactical_trigger(struct Thing *);
        int permission=tactical_trigger(p_person);
        int was_firing=p_person->Flag & TngF_TriggerUse;
        if (permission<0) p_person->Flag &= ~TngF_TriggerUse;
        if (permission>0) p_person->Flag |= TngF_TriggerUse;
        process_wielded_weapon(p_person);
        if (permission && !was_firing) p_person->Flag &= ~TngF_TriggerUse;
        if (permission<0 && was_firing) p_person->Flag |= TngF_TriggerUse;""")
for fn in ['uzi','minigun','long_range','laser','laser_elec','laser_beam']:
    i=w.index('void init_'+fn+'(struct Thing *p_owner')
    j=w.index('\n}',i)
    body=w[i:j]
    start=body.index('if (!thing_fire_shot_start_position(')
    stop=body.index('\n    }',start)+6
    body=body[:stop]+'''
    extern void workshop_fired(struct Thing *, int);
    workshop_fired(p_owner,wtype);'''+body[stop:]
    if fn in ('uzi','minigun','long_range'):
        body=patch_once(body,'    rhit = bul_path_end(','''    int aim[3]={cor_fin_x,cor_fin_y,cor_fin_z};
    rhit = bul_path_end(''')
        body=body.replace('thing_hit_by_bullet(p_hittng, wdef->HitDamage,','thing_hit_by_bullet(p_hittng, shot_hp,',1)
        body=patch_once(body,'if (status == 1)', 'if (status == 1 && shot_hp >= 0)')
        end=body.index('\n',body.index('    rhit = bul_path_end('))
        body=body[:end]+'''
    extern int cover_shot(struct Thing *,int,int,int,int,int,int,int,const int *,unsigned,int,int,int);
    extern int workshop_vector(struct Thing *,int);
    int shot_hp=cover_shot(p_owner,wtype,cor_beg_x,cor_beg_y,cor_beg_z,cor_fin_x,cor_fin_y,cor_fin_z,
        aim,rhit,(rhit&0x80000000)?status:0,wdef->HitDamage,wdmgtyp);'''+body[end:]
        body=patch_once(body,'-hitvec, 4, wdmgtyp','-hitvec, workshop_vector(p_owner,wtype), wdmgtyp')
    w=w[:i]+body+w[j:]
out.with_name('melchior-weapon.c').write_text(w)
