#pragma semicolon 1
#pragma newdecls required
#include <sourcemod>
#include <sdktools>
#include <cstrike>
#include <sdkhooks>

public Plugin myinfo = {name="CSS Local Halftime", author="Codex", description="12 round halftime, preserving clients and scores", version="1.6.0"};
ConVar enabled, halfRounds;
int rounds, savedT, savedCT, tWins, ctWins;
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
    if(!pending && StringToInt(newValue)>0) { rounds=0; swapped=false; ended=false; tWins=0; ctWins=0; RatingReset(); }
}
public void OnMapStart() { rounds=0; swapped=false; pending=false; ended=false; tWins=0; ctWins=0; RatingReset(); }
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
    // Self-counted wins (CS_GetTeamScore returns garbage after the 2026-12-16 CS:S update).
    if (winner==2) tWins++;
    else if (winner==3) ctWins++;
    RatingRoundEnd(winner,reason);
    rounds++;
    // The engine's own score counter restarts at zero after mp_restartgame, so the
    // scoreboard would drop the wins carried over at halftime. Rewrite the team
    // entity score from our self-counted totals after every round (SDKTools writes
    // the m_iScore netprop and updates the scoreboard immediately).
    SetTeamScore(2,tWins); SetTeamScore(3,ctWins);
    LogMessage("Completed round %d, winner=%d reason=%d",rounds,winner,reason);
    LogMessage("WINS T=%d CT=%d engineT=%d engineCT=%d halfRounds=%d",tWins,ctWins,GetTeamScore(2),GetTeamScore(3),halfRounds.IntValue);
    CreateTimer(0.1, RatingCheckFinish, _, TIMER_FLAG_NO_MAPCHANGE);
    if (!swapped && rounds==halfRounds.IntValue)
        CreateTimer(0.2, BeginHalf, _, TIMER_FLAG_NO_MAPCHANGE);
}
public Action BeginHalf(Handle timer)
{
    if (!Active() || swapped || rounds!=halfRounds.IntValue) return Plugin_Stop;
    pending=true; swapped=true;
    // Snapshot the self-counted squad scores instead of CS_GetTeamScore.
    savedT=tWins; savedCT=ctWins;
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
    // Wins follow the players: the T slot now holds the former CT squad.
    tWins=savedCT; ctWins=savedT;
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
    // CS_SetTeamScore relies on the CheckWinLimit gamedata offset that broke in the
    // 2026-12-16 update; SDKTools' SetTeamScore writes the team entity's m_iScore
    // netprop (resolved from the send table at runtime), so it still updates the board.
    SetTeamScore(2,savedCT); SetTeamScore(3,savedT);
    LogMessage("RESTORE_ENGINE T=%d CT=%d",GetTeamScore(2),GetTeamScore(3));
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
    ReplyToCommand(client,"[Halftime] enabled=%d completed=%d half=%d swapped=%d pending=%d T=%d CT=%d",Active(),rounds,halfRounds.IntValue,swapped,pending,tWins,ctWins);
    return Plugin_Handled;
}

