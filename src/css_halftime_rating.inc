// Transparent local approximation; NOT an implementation of proprietary HLTV 3.0.
enum { RS_Rounds, RS_Kills, RS_Deaths, RS_Damage, RS_Kast, RS_Survive, RS_Multi, RS_EcoKills, RS_EcoMulti, RS_EcoDeaths, RS_EcoDamage, RS_EcoKast, RS_MultiRounds, RS_Swing, RS_Count };

int ecoKills[MAXPLAYERS+1],ecoMulti[MAXPLAYERS+1];
int ratingStats[MAXPLAYERS+1][2][RS_Count], ratingSerial[MAXPLAYERS+1];
int rk[MAXPLAYERS+1], rd[MAXPLAYERS+1], damageTo[MAXPLAYERS+1][MAXPLAYERS+1];
int ecoDeaths[MAXPLAYERS+1], ecoDamage[MAXPLAYERS+1], ecoKast[MAXPLAYERS+1], swingMilli[MAXPLAYERS+1];
int killerSerial[MAXPLAYERS+1];
float diedAt[MAXPLAYERS+1];
bool participating[MAXPLAYERS+1], contributed[MAXPLAYERS+1], traded[MAXPLAYERS+1];
bool ratingFinished, ratingRoundOpen;
bool swingUsingContext;
#include "css_rating_economy.inc"
#include "css_rating_multikill.inc"

void RatingInit(){
 CreateTimer(0.1,RatingEquipmentTimer,_,TIMER_REPEAT);
 for(int c=1;c<=MaxClients;c++)if(IsClientInGame(c))OnClientPutInServer(c);
 HookEvent("player_hurt",RatingHurt);HookEvent("player_death",RatingDeath);
 SwingInit();
 fittedEcoCvar=CreateConVar("sm_local_rating_fitted_economy","1","Use fitted kill/death/damage weights starting next round",FCVAR_NONE,true,0.0,true,1.0);
 AntiInit();
 RegConsoleCmd("sm_rating",RatingCommand);
}
void RatingReset(){
 ratingFinished=false;ratingRoundOpen=false;
 for(int c=1;c<=MaxClients;c++){ratingSerial[c]=0;participating[c]=false;for(int h=0;h<2;h++)for(int j=0;j<RS_Count;j++)ratingStats[c][h][j]=0;}
}
void RatingEnsure(int c){
 int serial=GetClientSerial(c);if(ratingSerial[c]==serial)return;
 ratingSerial[c]=serial;for(int h=0;h<2;h++)for(int j=0;j<RS_Count;j++)ratingStats[c][h][j]=0;
}
void RatingRoundStart(){
 ratingRoundOpen=Active()&&!pending&&!ratingFinished;
 SwingRoundStart();
 fittedEcoRound=fittedEcoCvar.BoolValue;
 AntiRoundStart(swingUsingContext);
 for(int c=1;c<=MaxClients;c++){
  participating[c]=ratingRoundOpen&&IsClientInGame(c)&&GetClientTeam(c)>=2&&IsPlayerAlive(c);
  if(participating[c])RatingEnsure(c);
  rk[c]=rd[c]=0;contributed[c]=traded[c]=false;killerSerial[c]=0;diedAt[c]=0.0;
  ecoDeaths[c]=ecoDamage[c]=ecoKast[c]=swingMilli[c]=0;
  ecoKills[c]=ecoMulti[c]=0;economyAttacker[c]=0;economyGapKnown[c]=false;equipmentSerial[c]=0;
  for(int v=1;v<=MaxClients;v++)damageTo[c][v]=0;
 }
}
bool RatingLive(){return Active()&&ratingRoundOpen&&!pending&&!ended&&!ratingFinished;}
// A local manpower-only proxy, expressed in percentage points per round.
float LocalWinChance(int allies,int enemies){
 float a=float(allies*allies),e=float(enemies*enemies);
 return (a+e)>0.0?a/(a+e):0.0;
}
// Frozen 2026-12-13 fit; all values here are probability fractions until rounded.
ConVar swingCvar, swingRoundMinutes, swingC4Seconds;
float swingFreezeAt, swingPlantedAt, swingMapLogit;
float swingCredit[MAXPLAYERS+1];
const float SwingLegacyWeight=0.338095829;
const float SwingContextWeight=0.542689537;
const float SwingAssistWeight=0.296686021;
const float SwingResidualWeight=1.0;

void SwingInit(){
 swingCvar=CreateConVar("sm_local_rating_context_swing","1","Use fitted contextual Swing starting next round",FCVAR_NONE,true,0.0,true,1.0);
 swingRoundMinutes=FindConVar("mp_roundtime"); swingC4Seconds=FindConVar("mp_c4timer");
 HookEventEx("bomb_planted",SwingPlant);
}
void SwingRoundStart(){
 swingUsingContext=swingCvar.BoolValue;
 swingFreezeAt=-1.0;swingPlantedAt=-1.0;
 // Unknown/ported map: neutral cross-map intercept (rather than pretend layouts match).
 char map[PLATFORM_MAX_PATH];GetCurrentMap(map,sizeof(map));
 swingMapLogit=0.087491;
 if(StrEqual(map,"de_ancient"))swingMapLogit=0.0;
 else if(StrEqual(map,"de_anubis"))swingMapLogit=0.279500721;
 else if(StrEqual(map,"de_dust2"))swingMapLogit=0.183358192;
 else if(StrEqual(map,"de_inferno"))swingMapLogit=0.151447316;
 else if(StrEqual(map,"de_mirage"))swingMapLogit=0.044225099;
 else if(StrEqual(map,"de_nuke"))swingMapLogit=0.004937442;
 else if(StrEqual(map,"de_overpass"))swingMapLogit=-0.030820533;
 for(int c=1;c<=MaxClients;c++)swingCredit[c]=0.0;
}
void SwingFreeze(){
 if(!RatingLive()||swingFreezeAt>=0.0)return;
 swingFreezeAt=GetGameTime();
 int t,ct;SwingAlive(0,t,ct);
 if(t<1||ct<1||t>5||ct>5)swingUsingContext=false;
 AntiFreeze();
}
public void SwingPlant(Event event,const char[] name,bool broadcast){
 if(!RatingLive())return;swingPlantedAt=GetGameTime();
 for(int c=1;c<=MaxClients;c++)swingCredit[c]=0.0; // Residual only from post-plant contributions after a plant.
}
bool SwingParticipant(int c){
 return c>0&&c<=MaxClients&&participating[c]&&IsClientInGame(c)&&ratingSerial[c]==GetClientSerial(c);
}
void SwingAlive(int exclude,int &t,int &ct){
 t=0;ct=0;
 for(int c=1;c<=MaxClients;c++)if(c!=exclude&&SwingParticipant(c)&&IsPlayerAlive(c)){
  int team=GetClientTeam(c);if(team==2)t++;else if(team==3)ct++;
 }
}
float SwingElapsed(bool planted){
 float start=planted?swingPlantedAt:swingFreezeAt;
 if(start<0.0)return 0.0;
 float seconds=planted?(swingC4Seconds!=null?swingC4Seconds.FloatValue:0.0):(swingRoundMinutes!=null?swingRoundMinutes.FloatValue*60.0:0.0);
 if(seconds<=0.0)return 0.0;
 // Match the ratio among nominal CS2 round/plant times and elapsed-tick scales used to fit.
 if(planted)seconds*=41.0/40.0;
 float h=(GetGameTime()-start)/seconds;
 return h>1.0?1.0:h<0.0?0.0:h;
}
float SwingWinT(int t,int ct,bool planted,float h,float gear=0.0){
 if(ct==0)return 1.0;
 if(t==0&&!planted)return 0.0;
 float l=Logarithm((float(t)+0.5)/(float(ct)+0.5),2.718281828459045),d=float(t-ct);
 float z=0.042085287+2.267923791*l+0.658100164*d+swingMapLogit;
 if(planted)z+=0.024136263+0.094324732*l-0.011950129*d+1.935776345*h;
 else z-=0.142126019*h;
 if(gear!=0.0)z+=gear;
 return 1.0/(1.0+Exponential(-z));
}
int SwingAssist(Event e,int a,int v){
 int c=GetClientOfUserId(e.GetInt("assister",0));
 if(c!=a&&c!=v&&SwingParticipant(c)&&GetClientTeam(c)==GetClientTeam(a))return c;
 // CS:S often has no assister on player_death: use the eligible teammate with most recorded damage.
 int picked=0,best=39;
 for(int i=1;i<=MaxClients;i++)if(i!=a&&i!=v&&SwingParticipant(i)&&GetClientTeam(i)==GetClientTeam(a)&&damageTo[i][v]>best){
  best=damageTo[i][v];picked=i;
 }
 return picked;
}
void SwingKill(Event e,int a,int v){
 if(!SwingParticipant(a)||!SwingParticipant(v))return;
 int t,ct;SwingAlive(v,t,ct);
 bool onT=GetClientTeam(a)==2;
 int allies=onT?t:ct, enemies=onT?ct:t;
 if(allies<=0)return;
 float old=LocalWinChance(allies,enemies)-LocalWinChance(allies,enemies+1);
 if(!swingUsingContext||swingFreezeAt<0.0||allies>5||enemies+1>5){
  int change=RoundToNearest(old*100000.0);swingMilli[a]+=change;swingMilli[v]-=change;return;
 }
 bool planted=swingPlantedAt>=0.0;float h=SwingElapsed(planted);
 float preShift,postShift;GearShift(v,t,ct,preShift,postShift);
 float pre=SwingWinT(t+(onT?0:1),ct+(onT?1:0),planted,h,preShift);
 float post=SwingWinT(t,ct,planted,h,postShift);
 float q=onT?post-pre:pre-post;if(q<0.0)q=0.0;
 swingCredit[a]+=q;
 int total=RoundToNearest((SwingLegacyWeight*old+SwingContextWeight*q)*100000.0);
 int assist=SwingAssist(e,a,v);
 int share=assist>0?RoundToNearest(SwingAssistWeight*q*100000.0):0;
 if(share>total)share=total;
 swingMilli[a]+=total-share;swingMilli[v]-=total;
 if(share)swingMilli[assist]+=share;
}
void SwingSettle(int winner,int reason){
 if(!swingUsingContext||swingFreezeAt<0.0||(winner!=2&&winner!=3))return;
 if(reason!=view_as<int>(CSRoundEnd_TargetSaved)&&reason!=view_as<int>(CSRoundEnd_TargetBombed)&&reason!=view_as<int>(CSRoundEnd_BombDefused))return;
 int t,ct;SwingAlive(0,t,ct);
 if(t+ct<=0||t>5||ct>5)return;
 float credits=0.0;
 int last=0,losers=0,firstLoser=0,startT=0,startCT=0;
 for(int c=1;c<=MaxClients;c++)if(SwingParticipant(c)){
  int team=GetClientTeam(c);if(team==2)startT++;else if(team==3)startCT++;
  if(team==winner&&swingCredit[c]>0.0){credits+=swingCredit[c];last=c;}
  if(team==5-winner&&IsPlayerAlive(c)){losers++;if(!firstLoser)firstLoser=c;}
 }
 if(credits<=0.0||losers<=0||startT!=5||startCT!=5)return;
 bool planted=swingPlantedAt>=0.0;
 float unused,settleShift;GearShift(0,t,ct,unused,settleShift);
 float pT=SwingWinT(t,ct,planted,SwingElapsed(planted),settleShift);
 int total=RoundToNearest((winner==2?1.0-pT:pT)*SwingResidualWeight*100000.0);
 if(total<=0)return;
 int allocated=0;
 for(int c=1;c<=MaxClients;c++)if(SwingParticipant(c)){
  if(GetClientTeam(c)==winner&&swingCredit[c]>0.0){
   int share=c==last?total-allocated:RoundToFloor(float(total)*swingCredit[c]/credits);
   swingMilli[c]+=share;allocated+=share;
  }else if(GetClientTeam(c)==5-winner&&IsPlayerAlive(c)){
   swingMilli[c]-=total/losers+(c==firstLoser?total%losers:0);
  }
 }
}

float DuelWeight(int a,int v){
 float weight=1.0;
 if(economyAttacker[v]==GetClientSerial(a)&&economyVictim[v]==GetClientSerial(v))weight=economyWeight[v];
 else if(equipmentSerial[a]==GetClientSerial(a)&&equipmentSerial[v]==GetClientSerial(v))weight=EquipmentKillWeight(cachedEquipment[a],cachedEquipment[v]);
 return weight;
}
bool FitDuelGap(int a,int v,float &gap){
 if(economyAttacker[v]==GetClientSerial(a)&&economyVictim[v]==GetClientSerial(v)&&economyGapKnown[v]){
  gap=economyGap[v];return true;
 }
 if(equipmentSerial[a]==GetClientSerial(a)&&equipmentSerial[v]==GetClientSerial(v)&&cachedEquipment[a]>0.0&&cachedEquipment[v]>0.0){
  gap=cachedEquipment[v]-cachedEquipment[a];return true;
 }
 return false;
}
float RatingDamageWeight(int a,int v){
 if(!fittedEcoRound)return DuelWeight(a,v);
 float gap;if(!FitDuelGap(a,v,gap))return 1.0;
 return FittedEconomyWeight(Eco_Damage,gap,GetClientTeam(a),AntiDuel(a,v));
}
public void RatingHurt(Event e,const char[] n,bool b){
 if(!RatingLive())return;
 int a=GetClientOfUserId(e.GetInt("attacker")),v=GetClientOfUserId(e.GetInt("userid"));
 if(!a||!v||a==v||!participating[a]||!participating[v]||GetClientTeam(a)==GetClientTeam(v))return;
 // player_hurt reports damage before overkill clamping; health is post-hit.
 int damage=e.GetInt("dmg_health"),health=e.GetInt("health");
 if(health<0)damage+=health;
 // Remaining per-life health prevents arcade damage inflating ADR.
 int dealt;for(int i=1;i<=MaxClients;i++)dealt+=damageTo[i][v];
 if(damage>100-dealt)damage=100-dealt;
 if(damage>0){damageTo[a][v]+=damage;ecoDamage[a]+=RoundToNearest(float(damage)*RatingDamageWeight(a,v)*100.0);}
}
public void RatingDeath(Event e,const char[] n,bool b){
 if(!RatingLive())return;
 int a=GetClientOfUserId(e.GetInt("attacker")),v=GetClientOfUserId(e.GetInt("userid"));
 if(!v||!participating[v])return;rd[v]++;ecoDeaths[v]+=1000;
 if(!a||a==v||!participating[a]||GetClientTeam(a)==GetClientTeam(v))return;
 // Arcade plugins may bypass OnTakeDamage. Fall back to the last alive
 // equipment snapshot, never to the victim's already-dropped inventory.
 // Preserve original KAST/ecoMulti credits independently of the three new ratings.
 float legacy=DuelWeight(a,v);
 int legacyPoints=RoundToNearest(legacy*1000.0);
 ecoMulti[a]+=legacyPoints*MultiKillIncrement(rk[a]);
 if(fittedEcoRound){
  float gap;
  if(FitDuelGap(a,v,gap)){
   int side=GetClientTeam(a),anti=AntiDuel(a,v);
   ecoKills[a]+=RoundToNearest(FittedEconomyWeight(Eco_Kill,gap,side,anti)*1000.0);
   ecoDeaths[v]+=RoundToNearest(FittedEconomyWeight(Eco_Death,gap,side)*1000.0)-1000;
  }else ecoKills[a]+=1000; // Death already has one neutral point.
 }else{
  ecoKills[a]+=legacyPoints;
  ecoDeaths[v]+=RoundToNearest((1.0-legacy)*1000.0);
 }
 SwingKill(e,a,v);
 int credit=legacyPoints>1000?1000:legacyPoints;
 if(ecoKast[a]<credit)ecoKast[a]=credit;
 rk[a]++;contributed[a]=true;
 for(int i=1;i<=MaxClients;i++){
  if(i!=a&&participating[i]&&IsClientInGame(i)&&GetClientTeam(i)==GetClientTeam(a)&&damageTo[i][v]>=40){contributed[i]=true;if(ecoKast[i]<credit)ecoKast[i]=credit;}
  if(participating[i]&&IsClientInGame(i)&&GetClientTeam(i)==GetClientTeam(a)&&killerSerial[i]==GetClientSerial(v)&&GetGameTime()-diedAt[i]<=5.0)traded[i]=true;
 }
 killerSerial[v]=GetClientSerial(a);diedAt[v]=GetGameTime();
}
void RatingRoundEnd(int winner,int reason){
 if(!ratingRoundOpen||ratingFinished)return;
 SwingSettle(winner,reason);
 ratingRoundOpen=false;
 int h=swapped?1:0;
 for(int c=1;c<=MaxClients;c++)if(participating[c]&&IsClientInGame(c)&&ratingSerial[c]==GetClientSerial(c)){
  ratingStats[c][h][RS_Rounds]++;ratingStats[c][h][RS_Kills]+=rk[c];ratingStats[c][h][RS_Deaths]+=rd[c];
  ratingStats[c][h][RS_EcoKills]+=ecoKills[c];ratingStats[c][h][RS_EcoMulti]+=ecoMulti[c];
  int damage;for(int v=1;v<=MaxClients;v++)damage+=damageTo[c][v];ratingStats[c][h][RS_Damage]+=damage;
  bool alive=IsPlayerAlive(c);if(alive)ratingStats[c][h][RS_Survive]++;
  if(contributed[c]||alive||traded[c])ratingStats[c][h][RS_Kast]++;
  ratingStats[c][h][RS_EcoDeaths]+=ecoDeaths[c];
  ratingStats[c][h][RS_EcoDamage]+=ecoDamage[c];
  ratingStats[c][h][RS_EcoKast]+=(alive||traded[c])?1000:ecoKast[c];
  ratingStats[c][h][RS_Swing]+=swingMilli[c];
  if(rk[c]>=2)ratingStats[c][h][RS_MultiRounds]++;
  if(rk[c]>=2)ratingStats[c][h][RS_Multi]+=(rk[c]-1)*(rk[c]-1);
 }
}
float LocalRating(int s[RS_Count]){
 float r=float(s[RS_Rounds]);if(r<1.0)return 0.0;
 float ekpr=float(s[RS_EcoKills])/1000.0/r;
 float edpr=float(s[RS_EcoDeaths])/1000.0/r;
 float eadr=float(s[RS_EcoDamage])/100.0/r;
 float ekast=float(s[RS_EcoKast])/10.0/r;
 float mkRate=float(s[RS_MultiRounds])/r;
 float swing=float(s[RS_Swing])/1000.0/r;
 // Entry: frozen 6-feature monotone soft hinge. SHA-256: 092d47e00a0b9873246180b497ae90f270af2399006cabaca604e07bf7e931a1
 // Inputs: adjusted K/R, D/R, ADR, KAST pp, multi-kill rounds/R, Swing pp/R.
 float z = 0.08017467151154203;
 float u;
 u = (ekpr - 0.6787695277709477) / 0.2197555290457155;
 z += 0.09011704882969723*u + 0.0011076206734531927*(SquareRoot(1.0 + u*u) - 1.0);
 u = -(edpr - 0.6968252001655978) / 0.12339122844304869;
 z += 0.041665261817831686*u + 0.00036688450514506254*(SquareRoot(1.0 + u*u) - 1.0);
 u = (eadr - 73.94761904761903) / 20.976763086071237;
 z += 0.09933766729601884*u + 0.0005074410782344926*(SquareRoot(1.0 + u*u) - 1.0);
 u = (ekast - 69.77619047619046) / 11.116795734036415;
 z += 0.04213548897671589*u - 0.0006872512002804552*(SquareRoot(1.0 + u*u) - 1.0);
 u = (mkRate - 0.1592535866077478) / 0.09316921124120285;
 z += 0.019184474388237324*u - 0.0014631157054804927*(SquareRoot(1.0 + u*u) - 1.0);
 u = (swing - 0.41123809523809524) / 4.057314545886606;
 z += 0.15151222652566831*u + 0.0005408121778157499*(SquareRoot(1.0 + u*u) - 1.0);
 float value = 1.0 + z + 0.5110048305995147*(SquareRoot(1.0 + z*z) - 1.0);
 return value>0.0?value:0.0;
}
// Retain the publication guard shared by the panel and CSV.
float PublishedRating(int s[RS_Count]){
 float score=LocalRating(s);
 return score>0.0?score:0.0;
}
void RatingLine(int c,int half,char[] text,int size){
 int s[RS_Count];for(int j=0;j<RS_Count;j++)s[j]=half<2?ratingStats[c][half][j]:ratingStats[c][0][j]+ratingStats[c][1][j];
 if(!s[RS_Rounds]){Format(text,size,"%s: N/A (0 rounds)",half==0?"上半场":half==1?"下半场":"全场");return;}
 Format(text,size,"%s: %.2f | %dR K/D %d/%d ADR %.1f KAST %.1f%%",half==0?"上半场":half==1?"下半场":"全场",PublishedRating(s),s[RS_Rounds],s[RS_Kills],s[RS_Deaths],float(s[RS_Damage])/float(s[RS_Rounds]),100.0*float(s[RS_Kast])/float(s[RS_Rounds]));
}
void RatingInputs(int s[RS_Count],char[] line,int size){
 float r=float(s[RS_Rounds]);
 if(r<1.0){Format(line,size,"Model inputs: N/A");return;}
 Format(line,size,"eK=%.3f eD=%.3f eADR=%.2f eKAST=%.2f%% MK=%d Swing=%.3fpp/R",
  float(s[RS_EcoKills])/1000.0,float(s[RS_EcoDeaths])/1000.0,
  float(s[RS_EcoDamage])/100.0/r,float(s[RS_EcoKast])/10.0/r,
  s[RS_MultiRounds],float(s[RS_Swing])/1000.0/r);
}
void RatingShow(int c){
 RatingEnsure(c);
 Panel panel=new Panel();
 panel.SetTitle("Entry Rating · 本地近似评分");
 char line[256];
 PrintToConsole(c,"\n[Rating] Entry Rating | T %d : CT %d",CS_GetTeamScore(2),CS_GetTeamScore(3));
 for(int half=0;half<3;half++){
  RatingLine(c,half,line,sizeof(line));
  panel.DrawText(line);
  PrintToChat(c,"[Rating] %s",line);
  PrintToConsole(c,"[Rating] %s",line);
  int inputs[RS_Count];
  for(int j=0;j<RS_Count;j++){
   inputs[j]=half<2?ratingStats[c][half][j]:ratingStats[c][0][j]+ratingStats[c][1][j];
  }
  RatingInputs(inputs,line,sizeof(line));
  PrintToConsole(c,"[Rating] %s",line);
 }
 PrintToConsole(c,"[Rating] 本地近似评分，经济及 Swing 为本地估算。\n");
 panel.DrawText("Entry 拟合，经济及 Swing 为本地估算");
 panel.DrawItem("关闭");
 panel.Send(c,RatingPanel,20);
 delete panel;
}
public int RatingPanel(Menu m,MenuAction a,int c,int item){return 0;}
public Action RatingCommand(int c,int args){if(c>0&&Active())RatingShow(c);return Plugin_Handled;}
public Action RatingCheckFinish(Handle timer){
 if(!Active()||ratingFinished||!ended||pending)return Plugin_Stop;
 if(CS_GetTeamScore(2)<13&&CS_GetTeamScore(3)<13)return Plugin_Stop;
 ratingFinished=true;ratingRoundOpen=false;
 for(int c=1;c<=MaxClients;c++)if(IsClientInGame(c)&&!IsFakeClient(c))RatingShow(c);
 char path[PLATFORM_MAX_PATH],stamp[48];FormatTime(stamp,sizeof(stamp),"%Y%m%d-%H%M%S");BuildPath(Path_SM,path,sizeof(path),"logs/local-rating-%s.csv",stamp);
 File f=OpenFile(path,"w");if(f!=null){f.WriteLine("client_serial,segment,rounds,kills,deaths,damage,kast_rounds,survived,multi_extra,local_approx_rating,eco_kill_points,eco_multi_points,eco_deaths,eco_damage,eco_kast_rounds,multi_rounds,swing_pp_sum");
 for(int c=1;c<=MaxClients;c++)if(IsClientInGame(c)&&ratingSerial[c]==GetClientSerial(c))for(int h=0;h<3;h++){
 int s[RS_Count];for(int j=0;j<RS_Count;j++)s[j]=h<2?ratingStats[c][h][j]:ratingStats[c][0][j]+ratingStats[c][1][j];
 f.WriteLine("%d,%d,%d,%d,%d,%d,%d,%d,%d,%.4f,%.3f,%.3f,%.3f,%.2f,%.3f,%d,%.3f",ratingSerial[c],h,s[0],s[1],s[2],s[3],s[4],s[5],s[6],PublishedRating(s),float(s[RS_EcoKills])/1000.0,float(s[RS_EcoMulti])/1000.0,float(s[RS_EcoDeaths])/1000.0,float(s[RS_EcoDamage])/100.0,float(s[RS_EcoKast])/1000.0,s[RS_MultiRounds],float(s[RS_Swing])/1000.0);}delete f;}
 LogMessage("RATING_FINAL T=%d CT=%d report=%s",CS_GetTeamScore(2),CS_GetTeamScore(3),path);
 // Flush the client console messages before closing this listen server.
 CreateTimer(2.0,RatingReturnMenu,_,TIMER_FLAG_NO_MAPCHANGE);
 return Plugin_Stop;
}
public Action RatingReturnMenu(Handle timer){
 if(Active()&&ratingFinished){LogMessage("RATING_RETURN_MENU");ServerCommand("disconnect");}
 return Plugin_Stop;
}


