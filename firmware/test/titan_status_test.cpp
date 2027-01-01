#include "titan_status.h"
#include <cassert>
using namespace titan;
#define EQ(a,b) do{ std::string x=(a),y=(b); if(x!=y){printf("FAIL line %d: '%s' != '%s'\n",__LINE__,x.c_str(),y.c_str());bad++;} n++; }while(0)
int bad=0,n=0;
int main(){ setenv("TZ","America/Los_Angeles",1); tzset(); time_t T=1798788000; const uint32_t M=60000;
 auto nm=[](Status&s,uint32_t ms){return std::string(Status::name(s.state(ms)));};
 { Status s; s.set_power(true,1000,0); EQ(nm(s,99*M),"ON"); EQ(std::to_string(s.titan_rows(99*M,T).size()),"0"); }
 { Status s; s.hb_ever=true; s.set_power(false,0,0); EQ(nm(s,0),"OFF"); EQ(std::to_string(s.titan_rows(0,T).size()),"0");
   s.set_power(true,M,T); EQ(nm(s,2*M),"STARTING"); EQ(s.titan_rows(2*M,T)[0].left,"Power on"); EQ(nm(s,7*M),"NO RESPONSE"); EQ(s.titan_rows(7*M,T)[1].left,"No heartbeat yet");
   s.usb_linked=false; EQ(nm(s,7*M),"NO RESPONSE");
   assert(s.heartbeat("hb|Parity 42%|25|24|31",8*M,T)); EQ(nm(s,8*M),"ONLINE"); EQ(s.titan_rows(8*M,T)[1].right,"Parity 42%"); EQ(s.temps(8*M)[2],"31°");
   auto k=s.urgent_key(8*M), f=s.full_key(8*M,T); s.heartbeat("hb|Parity 43%|25|24|31",9*M,T+60); EQ(s.urgent_key(9*M),k); assert(s.full_key(9*M,T+60)!=f);
   s.heartbeat("hb|DISK FAILED|-|24|31",10*M,T); assert(s.urgent_key(10*M)!=k); assert(s.titan_rows(10*M,T)[1].alert); EQ(s.temps(10*M)[0],"-");
   EQ(nm(s,14*M+59999),"ONLINE"); EQ(nm(s,15*M),"USB UNPLUGGED"); s.usb_linked=true; EQ(nm(s,15*M),"NO RESPONSE"); EQ(s.titan_rows(15*M,T)[1].right,"unknown"); assert(s.temps(15*M).empty());
   EQ(s.titan_rows(15*M,T+90000)[0].right.substr(0,3),"Dec");
   s.heartbeat("hb",16*M,T); EQ(nm(s,16*M),"ONLINE"); EQ(s.titan_rows(16*M,T)[1].right,"unknown"); assert(s.temps(16*M).empty());
   assert(!s.heartbeat("hbx",16*M,T)); assert(!s.heartbeat("login:",16*M,T)); s.set_power(false,17*M,T); EQ(nm(s,17*M),"OFF"); EQ(s.titan_rows(17*M,T)[0].left,"Off since");
   s.set_power(true,18*M,T); EQ(nm(s,18*M),"STARTING"); }
 { Status s; EQ(s.box_rows()[0].left,"NO WI-FI"); s.wifi=true; s.box_ip="192.168.1.50"; EQ(s.box_rows()[0].right,"checking"); s.net_result(true,"203.0.113.7"); EQ(s.box_rows()[0].right,"203.0.113.7"); EQ(s.box_rows()[1].right,"192.168.1.50");
   auto k=s.urgent_key(0); s.net_result(false,""); EQ(s.box_rows()[0].right,"203.0.113.7"); EQ(s.urgent_key(0),k); assert(s.net_recheck()); s.net_result(false,""); EQ(s.box_rows()[0].right,"OFFLINE"); assert(!s.net_recheck()); assert(s.urgent_key(0)!=k); s.net_result(true,"203.0.113.8"); EQ(s.box_rows()[0].right,"203.0.113.8"); }
 { Status s; s.hb_ever=true; s.set_power(true,0xFFFFFFF0u-M,T); s.heartbeat("hb|OK|1|2|3",0xFFFFFFF0u,T); EQ(nm(s,M),"ONLINE"); EQ(nm(s,6*M),"NO RESPONSE"); }
 printf("%d checks, %d failed\n",n,bad); return bad; }
