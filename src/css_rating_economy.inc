// Project-selected coefficients, not HLTV duel win-probabilities.
float EquipmentKillWeight(float attackerTier,float victimTier){
 float weight=1.0+0.16*(victimTier-attackerTier);
 if(weight<0.45)return 0.45;
 if(weight>1.55)return 1.55;
 return weight;
}
float EquipmentTier(int client){
 // Use strongest carried firearm, so switching to a pistol/knife cannot
 // turn a full-buy player into an eco player for rating purposes.
 float strongest;
 char classname[64];
 for(int slot=0;slot<2;slot++){
  int gun=GetPlayerWeaponSlot(client,slot);if(gun<=MaxClients)continue;
  GetEntityClassname(gun,classname,sizeof(classname));float tier;
  if(StrEqual(classname,"weapon_awp")||StrEqual(classname,"weapon_g3sg1")||StrEqual(classname,"weapon_sg550"))tier=5.0;
  else if(StrEqual(classname,"weapon_scout"))tier=3.0;
  else if(slot==0){
   if(StrEqual(classname,"weapon_ak47")||StrEqual(classname,"weapon_m4a1")||StrEqual(classname,"weapon_aug")||StrEqual(classname,"weapon_sg552"))tier=4.0;
   else if(StrEqual(classname,"weapon_famas")||StrEqual(classname,"weapon_galil")||StrEqual(classname,"weapon_m249"))tier=3.0;
   else tier=2.0; // SMGs and shotguns: cost alone is not duel strength.
  }else tier=(StrEqual(classname,"weapon_glock")||StrEqual(classname,"weapon_usp"))?1.0:1.5;
  if(tier>strongest)strongest=tier;
 }
 if(GetEntProp(client,Prop_Send,"m_ArmorValue")>0)strongest+=0.25;
 if(GetEntProp(client,Prop_Send,"m_bHasHelmet"))strongest+=0.10;
 return strongest;
}
int economyAttacker[MAXPLAYERS+1];float economyWeight[MAXPLAYERS+1];
int equipmentSerial[MAXPLAYERS+1];float cachedEquipment[MAXPLAYERS+1];
public Action RatingEquipmentTimer(Handle timer){
 if(!Active()||!ratingRoundOpen||ratingFinished)return Plugin_Continue;
 for(int c=1;c<=MaxClients;c++)if(IsClientInGame(c)&&IsPlayerAlive(c)){
  cachedEquipment[c]=EquipmentTier(c);equipmentSerial[c]=GetClientSerial(c);
 }
 return Plugin_Continue;
}
public void OnClientPutInServer(int c){SDKHook(c,SDKHook_OnTakeDamage,RatingBeforeDamage);}
public Action RatingBeforeDamage(int victim,int &attacker,int &inflictor,float &damage,int &damageType){
 economyAttacker[victim]=0;
 if(attacker>0&&attacker<=MaxClients&&IsClientInGame(attacker)&&IsClientInGame(victim)&&attacker!=victim){
  economyAttacker[victim]=GetClientSerial(attacker);
  economyWeight[victim]=EquipmentKillWeight(EquipmentTier(attacker),EquipmentTier(victim));
 }
 return Plugin_Continue;
}
