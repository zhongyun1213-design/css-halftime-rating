// 1.5.2: three independently calibrated CS2 economy metrics; legacy eKAST retained.
ConVar fittedEcoCvar;
bool fittedEcoRound;
enum EcoTarget { Eco_Kill, Eco_Death, Eco_Damage };
float FittedEconomyWeight(EcoTarget target,float gap,int attackerTeam,int antiSign=0){
 if(gap>3.4375)gap=3.4375;
 if(gap< -3.4375)gap=-3.4375;
 float side=attackerTeam==2?1.0:attackerTeam==3?-1.0:0.0;
 // Independent anti-only refit: replace, never multiply the old estimates.
 // Only eK and damage improved reliably enough to include; preserve eD.
 if(antiSign!=0&&target!=Eco_Death){
  float a=float(antiSign);
  if(target==Eco_Kill)return 1.0487722251 + 0.1211555269*gap + 0.0055146509*side + 0.1144443206*a;
  return 1.0221309521 + 0.0952073056*gap + 0.0079768091*side + 0.1039007312*a;
 }
 if(target==Eco_Kill)return 1.0426310963 + 0.1291573786*gap + 0.0038129341*side;
 if(target==Eco_Death)return 1.0625880482 + 0.1271342522*gap + 0.0174877403*side;
 return 1.0179893380 + 0.1025369577*gap + 0.0056647398*side;
}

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
int economyAttacker[MAXPLAYERS+1], economyVictim[MAXPLAYERS+1];
float economyWeight[MAXPLAYERS+1], economyGap[MAXPLAYERS+1];
bool economyGapKnown[MAXPLAYERS+1];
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
 economyAttacker[victim]=0;economyGapKnown[victim]=false;
 if(attacker>0&&attacker<=MaxClients&&IsClientInGame(attacker)&&IsClientInGame(victim)&&attacker!=victim){
  economyAttacker[victim]=GetClientSerial(attacker);
  economyVictim[victim]=GetClientSerial(victim);
  float aTier=EquipmentTier(attacker),vTier=EquipmentTier(victim);
  economyWeight[victim]=EquipmentKillWeight(aTier,vTier);
  if(!IsPlayerAlive(attacker)&&equipmentSerial[attacker]==GetClientSerial(attacker))aTier=cachedEquipment[attacker];
  // A delayed hit may use the last known live attacker loadout. Do not infer a zero-tier player from missing state.
  economyGapKnown[victim]=(aTier>0.0&&vTier>0.0);
  economyGap[victim]=vTier-aTier;
 }
 return Plugin_Continue;
}

// 1.5.4: no automatic second-round assumption. Freeze all ten or use 1.5.3.
// The price scale is a deterministic CS:S proxy, not cash or live shop prices.
// Standardize both starter sidearms to 200; omit utility, kits and ammunition.
ConVar antiEcoCvar, gearSwingCvar;
bool antiEcoRound, gearSwingRound;
int antiStrong, gearSerial[MAXPLAYERS+1], gearTeam[MAXPLAYERS+1];
int gearOpen[4], gearValue[MAXPLAYERS+1];

void AntiInit(){
 antiEcoCvar=CreateConVar("sm_local_rating_anti_eco","1","Strict anti-eco eK/eADR correction next round (needs fitted economy)",FCVAR_NONE,true,0.0,true,1.0);
 gearSwingCvar=CreateConVar("sm_local_rating_gear_swing","1","Strict anti-eco team gear Swing next round (needs context Swing)",FCVAR_NONE,true,0.0,true,1.0);
}
void AntiRoundStart(bool usingContext){
 antiStrong=0;
 antiEcoRound=antiEcoCvar.BoolValue&&fittedEcoRound;
 gearSwingRound=gearSwingCvar.BoolValue&&usingContext;
}
int GearPrice(const char[] name,bool primary){
 if(!primary){
  if(StrEqual(name,"weapon_glock")||StrEqual(name,"weapon_usp"))return 200;
  if(StrEqual(name,"weapon_p228"))return 600;
  if(StrEqual(name,"weapon_deagle"))return 650;
  if(StrEqual(name,"weapon_elite"))return 800;
  if(StrEqual(name,"weapon_fiveseven"))return 750;
  return 0;
 }
 if(StrEqual(name,"weapon_tmp"))return 1250;
 if(StrEqual(name,"weapon_mac10"))return 1400;
 if(StrEqual(name,"weapon_mp5navy"))return 1500;
 if(StrEqual(name,"weapon_ump45")||StrEqual(name,"weapon_m3"))return 1700;
 if(StrEqual(name,"weapon_galil"))return 2000;
 if(StrEqual(name,"weapon_p90"))return 2350;
 if(StrEqual(name,"weapon_famas"))return 2250;
 if(StrEqual(name,"weapon_ak47"))return 2500;
 if(StrEqual(name,"weapon_m4a1"))return 3100;
 if(StrEqual(name,"weapon_sg552"))return 3500;
 if(StrEqual(name,"weapon_aug"))return 3500;
 if(StrEqual(name,"weapon_scout"))return 2750;
 if(StrEqual(name,"weapon_xm1014"))return 3000;
 if(StrEqual(name,"weapon_awp"))return 4750;
 if(StrEqual(name,"weapon_g3sg1"))return 5000;
 if(StrEqual(name,"weapon_sg550"))return 4200;
 if(StrEqual(name,"weapon_m249"))return 5750;
 return 0;
}
int AntiStrongTeam(float tTier,float ctTier,int tArmor,int ctArmor,int tPrimary,int ctPrimary){
 if(tTier>=16.5&&ctTier<=8.0&&tTier-ctTier>=11.0&&tPrimary>=4&&tArmor>=4&&ctPrimary==0&&ctArmor<=1)return 2;
 if(ctTier>=16.5&&tTier<=8.0&&ctTier-tTier>=11.0&&ctPrimary>=4&&ctArmor>=4&&tPrimary==0&&tArmor<=1)return 3;
 return 0;
}
void AntiFreeze(){
 antiStrong=0;
 if((!antiEcoRound&&!gearSwingRound)||rounds==0||(swapped&&rounds==halfRounds.IntValue))return;
 int count[4],primary[4],armor[4];float tiers[4];
 gearOpen[2]=0;gearOpen[3]=0;
 for(int c=1;c<=MaxClients;c++){
  gearSerial[c]=0;
  if(!IsClientInGame(c))continue;
  int team=GetClientTeam(c);if(team<2)continue;
  if(team>3||!SwingParticipant(c)||!IsPlayerAlive(c))return;
  count[team]++;
  int value=0;
  for(int slot=0;slot<2;slot++){
   int ent=GetPlayerWeaponSlot(c,slot);
   if(ent==-1)continue;
   if(ent<=MaxClients||!IsValidEntity(ent))return;
   char name[64];if(!GetEntityClassname(ent,name,sizeof(name)))return;
   int price=GearPrice(name,slot==0);if(!price)return;
   value+=price;
   if(slot==0)primary[team]++;
  }
  if(!value)return; // Never infer a weak player from missing gear.
  if(GetEntProp(c,Prop_Send,"m_ArmorValue")>0){
   armor[team]++;value+=GetEntProp(c,Prop_Send,"m_bHasHelmet")?1000:650;
  }
  tiers[team]+=EquipmentTier(c);
  gearValue[c]=value;gearOpen[team]+=value;
  gearSerial[c]=GetClientSerial(c);gearTeam[c]=team;
 }
 if(count[2]!=5||count[3]!=5)return;
 antiStrong=AntiStrongTeam(tiers[2],tiers[3],armor[2],armor[3],primary[2],primary[3]);
 if(antiStrong)LogMessage("RATING_ANTI round=%d strong=%d T=%d CT=%d eco=%d swing=%d",rounds+1,antiStrong,gearOpen[2],gearOpen[3],antiEcoRound,gearSwingRound);
}
// Invalidate for the rest of this round on any observed substitution or team change.
bool AntiRoster(){
 if(!antiStrong)return false;
 for(int c=1;c<=MaxClients;c++){
  if(gearSerial[c]!=0){
   if(SwingParticipant(c)&&gearSerial[c]==GetClientSerial(c)&&gearTeam[c]==GetClientTeam(c))continue;
  }else if(!IsClientInGame(c)||GetClientTeam(c)<2)continue;
  antiStrong=0;return false;
 }
 return true;
}
int AntiDuel(int a,int v){
 if(!antiEcoRound||!AntiRoster()||!gearSerial[a]||!gearSerial[v])return 0;
 return gearTeam[a]==antiStrong?-1:1;
}
float GearLogit(int t,int ct,int tOpen,int ctOpen,int tLive,int ctLive){
 float mu=float(tOpen+ctOpen)/10.0;
 return 1.6123076721*((float(tOpen-ctOpen)+(float(tLive)-mu*float(t))-(float(ctLive)-mu*float(ct)))/40000.0);
}
// Match SwingAlive: exclude the victim even when engine IsPlayerAlive is stale.
// For both sides of the kill use one clock and one frozen roster, no post-kill pickups.
void GearShift(int v,int t,int ct,float &pre,float &post){
 pre=0.0;post=0.0;
 if(!gearSwingRound||!AntiRoster())return;
 int live[4],count[4];
 for(int c=1;c<=MaxClients;c++)if(c!=v&&gearSerial[c]&&IsPlayerAlive(c)){
  int team=gearTeam[c];live[team]+=gearValue[c];count[team]++;
 }
 if(count[2]!=t||count[3]!=ct||(v&&!gearSerial[v]))return;
 post=GearLogit(t,ct,gearOpen[2],gearOpen[3],live[2],live[3]);
 if(v){
  int side=gearTeam[v];live[side]+=gearValue[v];count[side]++;
  pre=GearLogit(count[2],count[3],gearOpen[2],gearOpen[3],live[2],live[3]);
 }
}
