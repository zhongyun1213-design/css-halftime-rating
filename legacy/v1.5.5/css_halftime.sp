#pragma semicolon 1
#pragma newdecls required
#include <sourcemod>
#include <sdktools>
#include <cstrike>
#include <sdkhooks>

public Plugin myinfo = {name="CSS Local Halftime", author="Codex", description="12 round halftime, preserving clients and scores", version="1.5.5"};
ConVar enabled, halfRounds;
int rounds, savedT, savedCT;
bool swapped, pending, ended;
int serials[MAXPLAYERS+1], teams[MAXPLAYERS+1], kills[MAXPLAYERS+1], deaths[MAXPLAYERS+1], mvps[MAXPLAYERS+1];
#include "css_halftime_rating.inc"

public void OnPluginStart()
{
    enabled=CreateConVar("sm_local_halftime", "1", "Enable local listen-server halftime", FCVAR_NONE, true,0.0,true,1.0);
    halfRounds=CreateConVar("sm_local_halftime_rounds", "12", "Completed rounds before halftime", FCVAR_NONE,true,1.0,true,100.0);
    HookEvent("round_end", EndRound);
    HookEvent("round_start", StartRound);
    HookEvent("round_freeze_end", FreezeEnd);
    FindConVar("mp_restartgame").AddChangeHook(RestartChanged);
    RegConsoleCmd("sm_halftime_status", Status);
    RatingInit();
    FindConVar("mp_winlimit").AddChangeHook(MapLimitChanged);
    FindConVar("mp_maxrounds").AddChangeHook(MapLimitChanged);
    FindConVar("mp_timelimit").AddChangeHook(MapLimitChanged);
    AutoExecConfig(true,"css_halftime");
}
bool Active() { return enabled.BoolValue && !IsDedicatedServer(); }
public void MapLimitChanged(ConVar cvar,const char[] oldValue,const char[] newValue)
{
    // Native limits enter intermission before the delayed rating callback.
    // Clear them throughout the local match, including later map CFG changes.
    if(Active() && cvar.FloatValue!=0.0)cvar.FloatValue=0.0;
}
public void RestartChanged(ConVar cvar,const char[] oldValue,const char[] newValue)
{
    if(!pending && StringToInt(newValue)>0) { rounds=0; swapped=false; ended=false; RatingReset(); }
}
public void OnMapStart() { rounds=0; swapped=false; pending=false; ended=false; RatingReset(); }
public void OnConfigsExecuted()
{
    if (!Active()) return;
    FindConVar("mp_autoteambalance").IntValue=0;
    FindConVar("mp_limitteams").IntValue=0;
    FindConVar("mp_autokick").IntValue=0;
    FindConVar("mp_winlimit").IntValue=0;
    FindConVar("mp_maxrounds").IntValue=0;
    FindConVar("mp_timelimit").IntValue=0;
}
public Action CS_OnTerminateRound(float &delay,CSRoundEndReason &reason)
{
    // Keep the normal next-round timer behind the halftime restart, even when
    // another plugin ends rounds with a one-second delay. Otherwise a second
    // engine restart can erase scores after the first round_start restoration.
    if(Active() && !pending && !swapped && rounds==halfRounds.IntValue-1
       && reason!=CSRoundEnd_GameStart && delay<5.0)
    { delay=5.0; return Plugin_Changed; }
    return Plugin_Continue;
}
public void EndRound(Event event,const char[] name,bool dontBroadcast)
{
    if (!Active() || pending || ended) return;
    int winner=event.GetInt("winner");
    // Game commencing and restart notifications are not played rounds.
    int reason=event.GetInt("reason");
    if (reason==15 || reason==16 || (winner!=2 && winner!=3 && reason!=9)) return;
    ended=true;
    RatingRoundEnd(winner,reason);
    rounds++;
    LogMessage("Completed round %d, winner=%d reason=%d",rounds,winner,reason);
    CreateTimer(0.1, RatingCheckFinish, _, TIMER_FLAG_NO_MAPCHANGE);
    if (!swapped && rounds==halfRounds.IntValue)
        CreateTimer(0.2, BeginHalf, _, TIMER_FLAG_NO_MAPCHANGE);
}
public Action BeginHalf(Handle timer)
{
    if (!Active() || swapped || rounds!=halfRounds.IntValue) return Plugin_Stop;
    pending=true; swapped=true;
    savedT=CS_GetTeamScore(2); savedCT=CS_GetTeamScore(3);
    FindConVar("mp_autoteambalance").IntValue=0;
    FindConVar("mp_limitteams").IntValue=0;
    // All clients move in one server frame; the quota manager sees unchanged totals.
    for(int i=1;i<=MaxClients;i++)
    {
        serials[i]=0;
        if(!IsClientInGame(i) || GetClientTeam(i)<2) continue;
        serials[i]=GetClientSerial(i); teams[i]=GetClientTeam(i);
        kills[i]=GetClientFrags(i); deaths[i]=GetClientDeaths(i);
        mvps[i]=CS_GetMVPCount(i);
    }
    for(int i=1;i<=MaxClients;i++)
        if(serials[i]) CS_SwitchTeam(i, teams[i]==2 ? 3 : 2);
    // Let the engine reset equipment, money, spawns and loss bonuses together.
    // Restore personal and team scores on the resulting round_start.
    FindConVar("mp_restartgame").IntValue=1;
    PrintToChatAll("[Halftime] Switching sides. Players and scores are preserved.");
    LogMessage("HALFTIME snapshot T=%d CT=%d rounds=%d",savedT,savedCT,rounds);
    return Plugin_Stop;
}
public void StartRound(Event event,const char[] name,bool dontBroadcast)
{
    ended=false;
    RatingRoundStart();
    if(!pending) return;
    Restore();
    // Some engine score updates occur after the round_start dispatch.
    RequestFrame(RestoreFrame);
}
public void RestoreFrame(any data) { if(pending) Restore(); }
void Restore()
{
    CS_SetTeamScore(2,savedCT); SetTeamScore(2,savedCT);
    CS_SetTeamScore(3,savedT); SetTeamScore(3,savedT);
    for(int i=1;i<=MaxClients;i++)
    {
        if(!serials[i]) continue;
        int client=GetClientFromSerial(serials[i]);
        if(!client) { LogError("Halftime client disconnected, serial=%d",serials[i]); continue; }
        SetEntProp(client,Prop_Data,"m_iFrags",kills[i]);
        SetEntProp(client,Prop_Data,"m_iDeaths",deaths[i]);
        CS_SetMVPCount(client,mvps[i]);
    }
    LogMessage("RESTORE T=%d CT=%d",savedCT,savedT);
}
public void FreezeEnd(Event event,const char[] name,bool dontBroadcast)
{
    if(pending) { Restore(); pending=false; RatingRoundStart(); PrintToChatAll("[Halftime] Second half. Team scores follow your original squad."); }
    SwingFreeze();
}
public Action Status(int client,int args)
{
    ReplyToCommand(client,"[Halftime] enabled=%d completed=%d half=%d swapped=%d pending=%d T=%d CT=%d",Active(),rounds,halfRounds.IntValue,swapped,pending,CS_GetTeamScore(2),CS_GetTeamScore(3));
    return Plugin_Handled;
}


