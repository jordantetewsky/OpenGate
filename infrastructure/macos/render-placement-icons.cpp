// SPDX-License-Identifier: MIT
// Development renderer for the shared glyph; no windows or application input.
#include <QCoreApplication>
#include <QBuffer>
#include <QDataStream>
#include <QDir>
#include <QImage>
#include <QSaveFile>
#include <cstdio>
#include "../../src/core/panelplacementglyph.h"
static QImage render(int size,bool floating=false,bool follow=false,QIcon::State state=QIcon::Off) {
 QImage image(size,size,QImage::Format_ARGB32_Premultiplied);image.fill(Qt::transparent);
 QPainter painter(&image);Unbound::PanelPlacementGlyph glyph(floating,follow);glyph.paint(&painter,image.rect(),QIcon::Normal,state);return image;
}
int main(int argc,char **argv) {
 QCoreApplication app(argc,argv);if(argc!=3)return 2;
 const QString output=QString::fromLocal8Bit(argv[1]),pngs=QString::fromLocal8Bit(argv[2]);QDir().mkpath(pngs);
 const QList<int> sizes{16,20,24,32,40,48,64,96,128,256};QList<QByteArray> frames;
 for(int size:sizes) {
  auto image=render(size);if(image==render(size,true))return 3;
  if(render(size,false,true,QIcon::On)!=render(size,true))return 4;
  QByteArray bytes;QBuffer buffer(&bytes);buffer.open(QIODevice::WriteOnly);if(!image.save(&buffer,"PNG"))return 5;
  if(!image.save(pngs+"/opengate-"+QString::number(size)+".png","PNG"))return 6;frames.append(bytes);
 }
 QSaveFile file(output);if(!file.open(QIODevice::WriteOnly))return 7;
 QDataStream stream(&file);stream.setByteOrder(QDataStream::LittleEndian);stream<<quint16(0)<<quint16(1)<<quint16(sizes.size());
 quint32 offset=6+16*sizes.size();
 for(int i=0;i<sizes.size();++i){const quint8 dimension=sizes[i]==256?0:quint8(sizes[i]);stream<<dimension<<dimension<<quint8(0)<<quint8(0)<<quint16(1)<<quint16(32)<<quint32(frames[i].size())<<offset;offset+=frames[i].size();}
 for(const auto &frame:frames)if(stream.writeRawData(frame.constData(),frame.size())!=frame.size())return 8;
 if(stream.status()!=QDataStream::Ok || !file.commit())return 9;
 std::puts("PASS: OpenGate glyph states and ten transparent icon frames");return 0;
}
