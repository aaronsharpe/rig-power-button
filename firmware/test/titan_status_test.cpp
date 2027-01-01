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
 // ---- boot stages ----
 const uint32_t S=1000; auto row=[&](Status&s,uint32_t ms,size_t i){auto r=s.titan_rows(ms,T);return i<r.size()?r[i].left+(r[i].right.empty()?"":"="+r[i].right):std::string("-");};
 auto up=[&](Status&s,uint32_t ms){ s.hb_ever=true; s.set_power(false,0,0); s.set_power(true,ms,T); s.usb_event(Usb::RESET,ms+10*S,T); s.usb_event(Usb::MOUNTED,ms+10*S,T); s.tick(ms+16*S); s.usb_event(Usb::RESET,ms+40*S,T); s.usb_event(Usb::MOUNTED,ms+40*S,T); s.usb_event(Usb::SERIAL_SET_UP,ms+40*S,T); s.heartbeat("hb|OK|1|2|3",ms+100*S,T); };
 { Status s; s.hb_ever=true; s.set_power(false,0,0); s.set_power(true,M,T); EQ(nm(s,M+S),"STARTING"); s.usb_event(Usb::RESET,M+9*S,T); EQ(nm(s,M+9*S),"STARTING"); s.usb_event(Usb::MOUNTED,M+10*S,T); EQ(nm(s,M+10*S),"BIOS"); s.tick(M+20*S); EQ(nm(s,M+20*S),"BIOS");
   EQ(nm(s,M+10*S+5*M),"NO RESPONSE"); EQ(row(s,M+10*S+5*M,1),"Stuck in BIOS");
   s.usb_event(Usb::RESET,2*M,T); s.usb_event(Usb::MOUNTED,2*M,T); EQ(nm(s,2*M),"BIOS"); s.usb_event(Usb::SERIAL_SET_UP,2*M+S,T); EQ(nm(s,2*M+S),"BOOTING"); EQ(row(s,2*M+S,0).substr(0,8),"Power on"); EQ(nm(s,7*M+S),"NO RESPONSE"); EQ(row(s,7*M+S,1),"Stuck booting"); s.heartbeat("hb|Stopped|1|2|3",3*M,T); EQ(nm(s,3*M),"ONLINE"); }
 { Status s; up(s,M); uint32_t b=M+150*S; EQ(nm(s,b),"ONLINE"); // cable replugged, OS running
   s.usb_event(Usb::RESET,b,T); s.usb_event(Usb::MOUNTED,b+S,T); s.usb_event(Usb::SERIAL_SET_UP,b+2*S,T); s.tick(b+10*S); EQ(nm(s,b+10*S),"ONLINE"); }
 { Status s; up(s,M); uint32_t b=M+150*S; // hard reset, no goodbye
   s.usb_event(Usb::RESET,b,T); s.usb_event(Usb::MOUNTED,b+S,T); s.tick(b+2*S); EQ(nm(s,b+2*S),"ONLINE"); s.tick(b+6*S); EQ(nm(s,b+6*S),"BIOS"); EQ(row(s,b+6*S,0).substr(0,9),"Restarted"); s.usb_event(Usb::RESET,b+30*S,T); s.usb_event(Usb::MOUNTED,b+30*S,T); s.usb_event(Usb::SERIAL_SET_UP,b+31*S,T); EQ(nm(s,b+31*S),"BOOTING"); s.heartbeat("hb|OK|1|2|3",b+90*S,T); EQ(nm(s,b+90*S),"ONLINE"); }
 { Status s; up(s,M); uint32_t b=M+150*S; // reboot with a BIOS that ignores USB, no goodbye
   s.usb_event(Usb::RESET,b+60*S,T); s.usb_event(Usb::MOUNTED,b+60*S,T); s.usb_event(Usb::SERIAL_SET_UP,b+61*S,T); EQ(nm(s,b+61*S),"BOOTING"); }
 { Status s; up(s,M); uint32_t b=M+150*S; // clean reboot; cron still sends during the stop
   assert(s.bye("bye|reboot",b,T)); EQ(nm(s,b),"REBOOTING"); assert(!s.heartbeat("hb|OK|1|2|3",b+20*S,T)); EQ(nm(s,b+20*S),"REBOOTING"); s.usb_event(Usb::RESET,b+50*S,T); s.usb_event(Usb::MOUNTED,b+50*S,T); EQ(nm(s,b+51*S),"REBOOTING"); s.tick(b+56*S); EQ(nm(s,b+56*S),"BIOS"); s.usb_event(Usb::SERIAL_SET_UP,b+80*S,T); EQ(nm(s,b+80*S),"BOOTING"); assert(s.heartbeat("hb",b+120*S,T)); EQ(nm(s,b+120*S),"ONLINE"); }
 { Status s; up(s,M); uint32_t b=M+150*S; // clean shutdown
   s.bye("bye|shutdown",b,T); EQ(nm(s,b+S),"SHUTTING DOWN"); s.usb_event(Usb::RESET,b+40*S,T); s.set_power(false,b+60*S,T); EQ(nm(s,b+60*S),"OFF"); EQ(row(s,b+60*S,1),"Clean shutdown"); s.usb_event(Usb::RESET,b+70*S,T); s.usb_event(Usb::MOUNTED,b+70*S,T); s.tick(b+90*S); EQ(nm(s,b+90*S),"OFF"); s.set_power(true,b+100*S,T); EQ(nm(s,b+100*S),"STARTING"); }
 { Status s; up(s,M); uint32_t b=M+150*S; s.set_power(false,b,T); EQ(row(s,b,1),"No shutdown seen"); }
 { Status s; up(s,M); uint32_t b=M+150*S; s.bye("bye|shutdown",b,T); EQ(nm(s,b+5*M),"NO RESPONSE"); EQ(row(s,b+5*M,1),"Stuck stopping"); assert(s.heartbeat("hb",b+6*M,T)); EQ(nm(s,b+6*M),"ONLINE"); }
 { Status s; s.hb_ever=true; s.set_power(true,S,0); s.usb_event(Usb::RESET,2*S,0); s.usb_event(Usb::MOUNTED,2*S,0); s.usb_event(Usb::SERIAL_SET_UP,3*S,0); EQ(nm(s,4*S),"STARTING"); EQ(nm(s,6*M),"NO RESPONSE"); EQ(row(s,6*M,0),"No heartbeat yet"); } // box restarted, titan already up
 { Status s; s.set_power(true,S,0); s.usb_event(Usb::MOUNTED,2*S,0); s.usb_event(Usb::SERIAL_SET_UP,3*S,0); EQ(nm(s,4*S),"ON"); }
 { Status s; up(s,M); uint32_t b=M+150*S; s.usb_event(Usb::RESET,b,T); s.tick(b+20*S); EQ(nm(s,b+20*S),"ONLINE"); } // stray reset, e.g. cable pulled
 printf("%d checks, %d failed\n",n,bad); return bad; }
