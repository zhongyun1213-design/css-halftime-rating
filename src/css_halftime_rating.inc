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
#include "css_rating_economy.inc"
#include "css_rating_multikill.inc"

void RatingInit(){
 CreateTimer(0.1,RatingEquipmentTimer,_,TIMER_REPEAT);
 for(int c=1;c<=MaxClients;c++)if(IsClientInGame(c))OnClientPutInServer(c);
 HookEvent("player_hurt",RatingHurt);HookEvent("player_death",RatingDeath);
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
 for(int c=1;c<=MaxClients;c++){
  participating[c]=ratingRoundOpen&&IsClientInGame(c)&&GetClientTeam(c)>=2&&IsPlayerAlive(c);
  if(participating[c])RatingEnsure(c);
  rk[c]=rd[c]=0;contributed[c]=traded[c]=false;killerSerial[c]=0;diedAt[c]=0.0;
  ecoDeaths[c]=ecoDamage[c]=ecoKast[c]=swingMilli[c]=0;
  ecoKills[c]=ecoMulti[c]=0;economyAttacker[c]=0;equipmentSerial[c]=0;
  for(int v=1;v<=MaxClients;v++)damageTo[c][v]=0;
 }
}
bool RatingLive(){return Active()&&ratingRoundOpen&&!pending&&!ended&&!ratingFinished;}
// A local manpower-only proxy, expressed in percentage points per round.
float LocalWinChance(int allies,int enemies){
 float a=float(allies*allies),e=float(enemies*enemies);
 return (a+e)>0.0?a/(a+e):0.0;
}
float DuelWeight(int a,int v){
 float weight=1.0;
 if(economyAttacker[v]==GetClientSerial(a))weight=economyWeight[v];
 else if(equipmentSerial[a]==GetClientSerial(a)&&equipmentSerial[v]==GetClientSerial(v))weight=EquipmentKillWeight(cachedEquipment[a],cachedEquipment[v]);
 return weight;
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
 if(damage>0){damageTo[a][v]+=damage;ecoDamage[a]+=RoundToNearest(float(damage)*DuelWeight(a,v)*100.0);}
}
public void RatingDeath(Event e,const char[] n,bool b){
 if(!RatingLive())return;
 int a=GetClientOfUserId(e.GetInt("attacker")),v=GetClientOfUserId(e.GetInt("userid"));
 if(!v||!participating[v])return;rd[v]++;ecoDeaths[v]+=1000;
 if(!a||a==v||!participating[a]||GetClientTeam(a)==GetClientTeam(v))return;
 // Arcade plugins may bypass OnTakeDamage. Fall back to the last alive
 // equipment snapshot, never to the victim's already-dropped inventory.
 float weight=DuelWeight(a,v);
 int points=RoundToNearest(weight*1000.0);ecoKills[a]+=points;ecoMulti[a]+=points*MultiKillIncrement(rk[a]);
 // Mirrored equipment penalty, so a disadvantaged death costs less.
 ecoDeaths[v]+=RoundToNearest((1.0-weight)*1000.0);
 int allies,enemies;
 for(int i=1;i<=MaxClients;i++)if(i!=v && IsClientInGame(i) && participating[i] && IsPlayerAlive(i)){
  if(GetClientTeam(i)==GetClientTeam(a))allies++;
  else if(GetClientTeam(i)==GetClientTeam(v))enemies++;
 }
 if(allies>0){
  float delta=LocalWinChance(allies,enemies)-LocalWinChance(allies,enemies+1);
  int change=RoundToNearest(delta*100000.0);swingMilli[a]+=change;swingMilli[v]-=change;
 }
 int credit=points>1000?1000:points;
 if(ecoKast[a]<credit)ecoKast[a]=credit;
 rk[a]++;contributed[a]=true;
 for(int i=1;i<=MaxClients;i++){
  if(i!=a&&participating[i]&&IsClientInGame(i)&&GetClientTeam(i)==GetClientTeam(a)&&damageTo[i][v]>=40){contributed[i]=true;if(ecoKast[i]<credit)ecoKast[i]=credit;}
  if(participating[i]&&IsClientInGame(i)&&GetClientTeam(i)==GetClientTeam(a)&&killerSerial[i]==GetClientSerial(v)&&GetGameTime()-diedAt[i]<=5.0)traded[i]=true;
 }
 killerSerial[v]=GetClientSerial(a);diedAt[v]=GetGameTime();
}
void RatingRoundEnd(){
 if(!ratingRoundOpen||ratingFinished)return;ratingRoundOpen=false;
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
 float z=0.586072*ekpr-0.361260*edpr+0.005163*eadr+0.002190*ekast-0.040099*mkRate+0.044114*swing+0.417709;
 return 0.235157+0.618918*z+0.136823*z*z;
}
void RatingLine(int c,int half,char[] text,int size){
 int s[RS_Count];for(int j=0;j<RS_Count;j++)s[j]=half<2?ratingStats[c][half][j]:ratingStats[c][0][j]+ratingStats[c][1][j];
 if(!s[RS_Rounds]){Format(text,size,"%s: N/A (0 rounds)",half==0?"上半场":half==1?"下半场":"全场");return;}
 Format(text,size,"%s: %.2f | %dR K/D %d/%d ADR %.1f KAST %.1f%%",half==0?"上半场":half==1?"下半场":"全场",LocalRating(s),s[RS_Rounds],s[RS_Kills],s[RS_Deaths],float(s[RS_Damage])/float(s[RS_Rounds]),100.0*float(s[RS_Kast])/float(s[RS_Rounds]));
}
void RatingInputs(int s[RS_Count],char[] line,int size){
 float r=float(s[RS_Rounds]);
 if(r<1.0){Format(line,size,"Model inputs: N/A");return;}
 Format(line,size,"eK=%.3f eD=%.3f eADR=%.2f eKAST=%.2f%% MK=%d SwingProxy=%.3fpp/R",
  float(s[RS_EcoKills])/1000.0,float(s[RS_EcoDeaths])/1000.0,
  float(s[RS_EcoDamage])/100.0/r,float(s[RS_EcoKast])/10.0/r,
  s[RS_MultiRounds],float(s[RS_Swing])/1000.0/r);
}
void RatingShow(int c){
 RatingEnsure(c);
 Panel panel=new Panel();
 panel.SetTitle("Eco6 Poly2 Rating · 本地近似评分");
 char line[256];
 PrintToConsole(c,"\n[Rating] Eco6 Poly2 Rating | T %d : CT %d",CS_GetTeamScore(2),CS_GetTeamScore(3));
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
 PrintToConsole(c,"[Rating] 本地近似评分，经济与Swing使用本地估算。\n");
 panel.DrawText("Antigravity Poly2，经济与Swing使用本地估算");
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
 f.WriteLine("%d,%d,%d,%d,%d,%d,%d,%d,%d,%.4f,%.3f,%.3f,%.3f,%.2f,%.3f,%d,%.3f",ratingSerial[c],h,s[0],s[1],s[2],s[3],s[4],s[5],s[6],LocalRating(s),float(s[RS_EcoKills])/1000.0,float(s[RS_EcoMulti])/1000.0,float(s[RS_EcoDeaths])/1000.0,float(s[RS_EcoDamage])/100.0,float(s[RS_EcoKast])/1000.0,s[RS_MultiRounds],float(s[RS_Swing])/1000.0);}delete f;}
 LogMessage("RATING_FINAL T=%d CT=%d report=%s",CS_GetTeamScore(2),CS_GetTeamScore(3),path);
 // Flush the client console messages before closing this listen server.
 CreateTimer(2.0,RatingReturnMenu,_,TIMER_FLAG_NO_MAPCHANGE);
 return Plugin_Stop;
}
public Action RatingReturnMenu(Handle timer){
 if(Active()&&ratingFinished){LogMessage("RATING_RETURN_MENU");ServerCommand("disconnect");}
 return Plugin_Stop;
}


