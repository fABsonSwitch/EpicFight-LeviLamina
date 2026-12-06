#include "ll/api/Versions.h"
#include "ll/api/mod/NativeMod.h"
#include "ll/api/mod/RegisterHelper.h"
#include "ll/api/memory/Hook.h"
#include "mc/client/player/LocalPlayer.h"
#include "mc/legacy/ActorRuntimeID.h"
#include <Windows.h>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <vector>
namespace epic_native {
static std::atomic<bool> enabled{false};
static std::atomic<unsigned> generation{0};
static auto& logger(){return ll::mod::NativeMod::current()->getLogger();}
static bool versionOK(){
 auto v=ll::getLoaderVersion();
 if(v.major!=26||v.minor!=60||v.patch!=13)return false;
 wchar_t path[32768];auto n=GetModuleFileNameW(nullptr,path,32768);if(!n||n>=32768)return false;
 DWORD ignored=0;auto bytes=GetFileVersionInfoSizeW(path,&ignored);if(!bytes||bytes>1024*1024)return false;
 std::vector<std::byte> data(bytes);if(!GetFileVersionInfoW(path,0,bytes,data.data()))return false;
 VS_FIXEDFILEINFO* f=nullptr;UINT size=0;
 if(!VerQueryValueW(data.data(),L"\\",reinterpret_cast<void**>(&f),&size)||!f||size<sizeof(*f)||f->dwSignature!=0xfeef04bd)return false;
 return HIWORD(f->dwFileVersionMS)==1&&LOWORD(f->dwFileVersionMS)==26&&HIWORD(f->dwFileVersionLS)==60&&LOWORD(f->dwFileVersionLS)==5;
}
LL_TYPE_INSTANCE_HOOK(PlayerTick,ll::memory::HookPriority::Normal,LocalPlayer,&LocalPlayer::$normalTick,void){
 origin();
 if(!enabled.load())return;
 // Read-only diagnostic: no camera, input, animations, damage or movement mutation.
 struct Observation{unsigned gen{};std::uint64_t id{};int dim{};bool ready{},sleeping{};};
 static thread_local Observation previous;
 try{
   auto g=generation.load();
   if(!isAlive()||!hasRuntimeID()){previous={};return;}
   auto id=static_cast<std::uint64_t>(getRuntimeID().rawID);
   auto dim=static_cast<int>(getDimensionId());auto sleeping=isSleeping();
   if(!previous.ready||previous.gen!=g||previous.id!=id||previous.dim!=dim||previous.sleeping!=sleeping){
      logger().info("Epic Fight native lifecycle observer: dimension={} sleeping={}",dim,sleeping);
      previous={g,id,dim,true,sleeping};
   }
 }catch(...){previous={};}
}
class Mod{
 bool installed=false;
public:
 static Mod& instance(){static Mod m;return m;}
 bool load(){logger().info("EpicFight native SDK observer 0.0.2; gameplay integration not enabled");return true;}
 bool enable(){
   if(installed)return true;
   try{
      if(!versionOK()){logger().warn("Unsupported runtime; no hooks installed");return true;}
      if(PlayerTick::hook(true)!=0){logger().error("LocalPlayer tick hook unavailable");return true;}
      installed=true;generation.fetch_add(1);enabled=true;return true;
   }catch(...){return false;}
 }
 bool disable(){enabled=false;generation.fetch_add(1);if(!installed)return true;if(!PlayerTick::unhook(true))return false;installed=false;return true;}
};
}
LL_REGISTER_MOD(epic_native::Mod,epic_native::Mod::instance());
