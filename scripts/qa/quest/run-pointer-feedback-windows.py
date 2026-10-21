#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Exercise production feedback geometry, extracted D3D state scope and bounded log writer."""
import argparse,json,pathlib,subprocess,os,re
root=pathlib.Path(__file__).resolve().parents[3]
p=argparse.ArgumentParser(description=__doc__);p.add_argument('--tools',type=pathlib.Path,required=True)
tools=json.loads(p.parse_args().tools.read_text());work=root/'work/pointer-feedback-smoke';work.mkdir(exist_ok=True)
source=(root/'GeneralsMD/Code/GameEngineDevice/Source/QuestVR/QuestVRInput.cpp').read_text()
production=source[source.index('class QuestFeedbackLine3DClass'):source.index('// GeneralsX @bugfix Codex 18/09/2026 Selection feedback')]
(work/'pointer-render-production.inc').write_text(production)
constants=sorted(set(re.findall(r'\bD3D[A-Z][A-Z0-9_]*\b',production)) - {'D3DMATRIX','D3DRENDERSTATETYPE','D3DTEXTURESTAGESTATETYPE'})
model=r'''
using HRESULT=std::int32_t; using DWORD=std::uint32_t; using D3DRENDERSTATETYPE=int; using D3DTEXTURESTAGESTATETYPE=int;
constexpr HRESULT S_OK=0,E_FAIL=-1; constexpr int FALSE=0,TRUE=1,ANDROID_LOG_ERROR=6;
#define SUCCEEDED(v) ((v)>=0)
#define FAILED(v) ((v)<0)
#define W3DMPO_CODE(c)
struct D3DMATRIX {union {float m[4][4];struct {float _11,_12,_13,_14,_21,_22,_23,_24,_31,_32,_33,_34,_41,_42,_43,_44;};};};
struct Vector3 {float X,Y,Z;Vector3(float x=0,float y=0,float z=0):X(x),Y(y),Z(z){}};
struct RenderInfoClass {};
class Line3DClass {bool hidden=false;public:float Length=0,Width=0;std::uint32_t Color=0xff00ff00;
Line3DClass(const Vector3&,const Vector3&,float,float,float,float,float){} virtual ~Line3DClass()=default;
virtual void Render(RenderInfoClass&){} void Set_Sort_Level(int){} bool Is_Hidden(){return hidden;} void Set_Hidden(bool h){hidden=h;}};
int __android_log_print(int,const char*,const char*,...){return 0;}
struct FakeDevice {
 std::map<int,DWORD> state{{-1,77},{-2,88}}; std::map<DWORD,std::map<int,DWORD>> blocks;
 unsigned created=0,deleted=0,calls=0,failAt=0; std::vector<QuestPointer::Vertex> vertices;
 HRESULT change(int key,DWORD value) { if (++calls==failAt) return E_FAIL;state[key]=value;return S_OK; }
 HRESULT CreateStateBlock(int,DWORD *id){if (++calls==failAt)return E_FAIL;*id=++created;blocks[*id]=state;return S_OK;}
 HRESULT ApplyStateBlock(DWORD id){state=blocks.at(id);return S_OK;}
 HRESULT DeleteStateBlock(DWORD id){blocks.erase(id);++deleted;return S_OK;}
 HRESULT SetRenderState(int key,DWORD value){return change(1000+key,value);}
 HRESULT SetTextureStageState(DWORD index,int key,DWORD value){return change(2000+int(index)*100+key,value);}
 HRESULT SetTransform(int,const D3DMATRIX*){return change(-3,1);}
 HRESULT SetVertexShader(DWORD value){return change(-4,value);}
 HRESULT SetPixelShader(DWORD value){return change(-5,value);}
 HRESULT SetTexture(DWORD index,void*){return change(-6-int(index),0);}
 HRESULT DrawPrimitiveUP(int,unsigned n,const void *data,unsigned stride){assert(n==12&&stride==16);state[-1]=0;const auto *v=static_cast<const QuestPointer::Vertex*>(data);vertices.assign(v,v+36);return S_OK;}
};
using IDirect3DDevice8=FakeDevice;
struct DX8Wrapper {inline static FakeDevice *current=nullptr;static FakeDevice *_Get_D3D_Device8(){return current;}static DWORD Convert_Color(DWORD c){return c;}static void Invalidate_Cached_Render_States(){assert(false);}};
'''
(work/'pointer-render-model.inc').write_text('enum {'+','.join(f'{c}={i+1}' for i,c in enumerate(constants))+'};\n'+model)
compiler=pathlib.Path(tools['hostCxxRuntime'])/'clang++.exe';exe=work/'pointer-feedback.exe'
subprocess.run([str(compiler),'-std=c++17','-O1','-static','-I'+str(work),'-I'+str(root/'Core/GameEngineDevice/Include'),str(root/'scripts/qa/quest/test-pointer-feedback.cpp'),'-o',str(exe)],check=True,env=dict(os.environ,TMP=str(work),TEMP=str(work)))
result=subprocess.run([str(exe),str(work/'logs')],capture_output=True,text=True,timeout=60)
print(result.stdout+result.stderr);assert result.returncode==0
report=dict(status='POINTER_FEEDBACK_HOST_PASS',cases=int(re.search(r'PASS (\d+)',result.stdout)[1]),scope='Production geometry/logging and extracted production D3D pass/line with stateful API double; not actual GPU/Quest evidence',headset='NOT_TESTED')
(root/'work/evidence/pointer-feedback-host.json').write_text(json.dumps(report,indent=2)+'\n')
