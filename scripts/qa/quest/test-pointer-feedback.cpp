// SPDX-License-Identifier: GPL-3.0-or-later
#include "VRDevice/QuestPointerGeometry.h"
#include "VRDevice/QuestPointerDiagnostics.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <limits>
#include <iostream>
#include <map>
#include <vector>
#include <cstring>
#include "pointer-render-model.inc"
#include "pointer-render-production.inc"

int main(int argc,char **argv) {
    assert(argc==2);
    unsigned cases=0;
    for (float scale:{20.0f,500.0f,4000.0f}) for (unsigned axis=0;axis<3;++axis)
    for (unsigned i=1;i<5000;++i) {
        QuestPointer::Point start{1200,-700,30},end=start;
        const float length=scale*(0.01f+float(i%100)/10.0f);
        if (axis==0) end.x+=length;
        if (axis==1) end.y+=length;
        if (axis==2) end.z+=length;
        const auto mesh=QuestPointer::build(start,end,0.004f*scale,0xff00ff00);
        assert(mesh.valid&&mesh.length>0&&mesh.width>0);
        for (const auto &v:mesh.vertices) assert(std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z)&&v.color==0xff00ff00);
        const auto reference=QuestPointer::build(start,end,mesh.width,0xff00ff00);
        assert(std::memcmp(mesh.vertices.data(),reference.vertices.data(),sizeof(mesh.vertices))==0);
        ++cases;
    }
    for (float invalid:{0.0f,-1.0f,std::numeric_limits<float>::infinity(),std::numeric_limits<float>::quiet_NaN()}) {
        assert(!QuestPointer::build({0,0,0},{1,0,0},invalid,0).valid); ++cases;
    }
    assert(!QuestPointer::build({0,0,0},{0,0,0},1,0).valid); ++cases;
    assert(!QuestPointer::build({NAN,0,0},{1,0,0},1,0).valid); ++cases;

    // Execute the extracted production pass/line, not a rewritten renderer.
    for (unsigned failure=0;failure<=34;++failure) {
        FakeDevice device; DX8Wrapper::current=&device;
        device.failAt=failure;
        const auto original=device.state;
        {
            QuestFeedbackPass pass(&device);
            if (SUCCEEDED(pass.setup)) {
                QuestFeedbackLine3DClass line({0,0,0},{10,0,0},1,0,1,0,1);
                RenderInfoClass info;
                line.Render(info);
                assert(line.draws==1&&line.geometry().valid);
            }
            pass.finish(); pass.finish();
        }
        assert(device.state==original&&device.blocks.empty());
        assert(device.created==device.deleted);
        ++cases;
    }
    {
        FakeDevice device; DX8Wrapper::current=&device;
        QuestFeedbackPass pass(&device);
        assert(SUCCEEDED(pass.setup));
        QuestFeedbackLine3DClass ray({0,0,0},{1,0,0},1,0,1,0,1);
        RenderInfoClass info;
        for (unsigned i=0;i<10000;++i) {
            const float length=i%2?5000.0f:0.01f;
            ray.Reset({0,0,0},{length,0,0},0.004f);
            ray.Render(info);
            assert(ray.geometry().valid&&std::fabs(ray.geometry().length-length)<0.0001f);
            assert(device.vertices[0].x!=device.vertices[35].x||device.vertices[0].y!=device.vertices[35].y||device.vertices[0].z!=device.vertices[35].z);
            ++cases;
        }
        ray.Set_Hidden(true); const auto before=ray.draws; ray.Render(info); assert(ray.draws==before); ++cases;
    }

    const std::filesystem::path folder(argv[1]);
    std::filesystem::create_directories(folder);
    for (const auto &entry:std::filesystem::directory_iterator(folder)) std::filesystem::remove(entry.path());
    const auto path=folder.string();
    QuestPointer::Diagnostics logger;
    assert(!logger.initialize(path.c_str())); logger.close(); ++cases;
    std::ofstream(folder/"quest_pointer_diagnostics.enabled").put('1');
    assert(logger.initialize(path.c_str())&&logger.due()&&!logger.due()); ++cases;
    const std::string row(1000,'x');
    for (unsigned i=0;i<2000;++i) logger.write(row.c_str());
    logger.write(std::string(QuestPointer::Diagnostics::limit*2,'y').c_str());
    logger.close();
    for (auto name:{"quest-pointer.log","quest-pointer.log.prev"}) {
        const auto size=std::filesystem::file_size(folder/name);
        assert(size>0&&size<=QuestPointer::Diagnostics::limit); ++cases;
    }
    std::ofstream(folder/"logging_off").put('1');
    assert(!logger.initialize(path.c_str())); logger.close(); ++cases;
    std::filesystem::remove(folder/"logging_off");
    std::filesystem::remove(folder/"quest_pointer_diagnostics.enabled");
    assert(!logger.initialize(path.c_str())); ++cases;
    std::cout<<"PASS "<<cases<<" pointer geometry, extracted renderer/state-lifetime and bounded recorder cases; actual Quest pixels pending\n";
}
