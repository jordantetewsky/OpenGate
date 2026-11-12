// SPDX-License-Identifier: MIT
#pragma once
#include <QStringList>
namespace Unbound {
enum class SpeedEditorTone { SpaceGray, DarkGray, White, Red, Dial };
// Single physical-control inventory shared by the diagram and profile validation.
template<class Visitor> void visitSpeedEditorControls(Visitor add) {
    using T=SpeedEditorTone;
        // Physical rows and group spacing follow Blackmagic's Speed Editor.
        add("smart_insrt", "SMART\nINSRT", "CLIP", T::SpaceGray, 0, 0);
        add("appnd", "APPND", "CLIP", T::SpaceGray, 1, 0);
        add("ripl_owr", "RIPL\nO/WR", "", T::SpaceGray, 2, 0);
        add("close_up", "CLOSE\nUP", "YPOS", T::SpaceGray, 0, 1);
        add("place_on_top", "PLACE\nON TOP", "", T::SpaceGray, 1, 1);
        add("src_owr", "SRC\nO/WR", "", T::SpaceGray, 2, 1);
        add("in", "IN", "CLR", T::White, 0, 2.4, 1.5);
        add("out", "OUT", "CLR", T::White, 1.5, 2.4, 1.5);
        add("trim_in", "TRIM\nIN", "", T::DarkGray, 0, 3.4);
        add("trim_out", "TRIM\nOUT", "", T::DarkGray, 1, 3.4);
        add("roll", "ROLL", "SLIDE", T::DarkGray, 2, 3.4);
        add("slip_src", "SLIP\nSRC", "", T::DarkGray, 0, 4.4);
        add("slip_dest", "SLIP\nDEST", "", T::DarkGray, 1, 4.4);
        add("trans_dur", "TRANS\nDUR", "SET", T::DarkGray, 2, 4.4);
        add("cut", "CUT", "", T::SpaceGray, 0, 5.4);
        add("dis", "DIS", "", T::SpaceGray, 1, 5.4);
        add("smth_cut", "SMTH\nCUT", "", T::SpaceGray, 2, 5.4);

        add("esc", "ESC", "UNDO", T::SpaceGray, 3.7, 0);
        add("sync_bin", "SYNC\nBIN", "", T::SpaceGray, 4.7, 0);
        add("audio_level", "AUDIO\nLEVEL", "MARK", T::DarkGray, 5.7, 0);
        add("full_view", "FULL\nVIEW", "RVW", T::Red, 6.7, 0);
        add("trans", "TRANS", "TITLE", T::SpaceGray, 3.7, 1);
        add("split", "SPLIT", "MOVE", T::SpaceGray, 4.7, 1);
        add("snap", "SNAP", "", T::SpaceGray, 5.7, 1);
        add("ripl_del", "RIPL\nDEL", "", T::SpaceGray, 6.7, 1);
        for (int row = 0; row < 3; ++row) for (int column = 0; column < 3; ++column) {
            const int number = (2 - row) * 3 + column + 1;
            const auto id = QString("cam_%1").arg(number);
            const auto legend = QString("CAM\n%1").arg(number);
            add(id, legend, {}, T::DarkGray, 3.7 + column, 2.4 + row);
        }
        add("live_owr", "LIVE\nO/WR", "RND", T::DarkGray, 6.7, 2.4);
        add("video_only", "VIDEO\nONLY", "", T::SpaceGray, 6.7, 3.4);
        add("audio_only", "AUDIO\nONLY", "", T::SpaceGray, 6.7, 4.4);
        add("stop_play", "STOP/PLAY", "", T::SpaceGray, 3.7, 5.4, 4);

        add("source", "SOURCE", "", T::SpaceGray, 8.4, 0, 1.5);
        add("timeline", "TIMELINE", "", T::SpaceGray, 9.9, 0, 1.5);
        add("shtl", "SHTL", "", T::White, 8.4, 1.4);
        add("jog", "JOG", "", T::White, 9.4, 1.4);
        add("scrl", "SCRL", "", T::White, 10.4, 1.4);
        add("dial", "Search Dial", "", T::Dial, 8.35, 3.25, 3.15, 3.15);
}
inline QStringList speedEditorControlIds() {
    QStringList ids;
    visitSpeedEditorControls([&](QString id,QString,QString,SpeedEditorTone,qreal,qreal,qreal=1.,qreal=1.){ids.append(id);});
    return ids;
}
inline bool speedEditorNativeMode(const QString &key) {return key=="shtl" || key=="jog" || key=="scrl";}
inline QString speedEditorControlName(const QString &key) {
    QString name=key;
    visitSpeedEditorControls([&](QString id,QString legend,QString,SpeedEditorTone,qreal,qreal,qreal=1.,qreal=1.){
        if(id==key)name=legend.simplified();
    });
    return name;
}
}
