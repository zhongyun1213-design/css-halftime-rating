// Incremental form of max(kills-1, 0)^2. Applying each kill's equipment
// weight here preserves the context of that particular extra kill.
int MultiKillIncrement(int previousKills){
 return previousKills>=1 ? 2*previousKills-1 : 0;
}
