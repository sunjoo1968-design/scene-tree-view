// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include "scene_graph.h"
#include "obs_bridge.h"
#include <obs.hpp>
#include <QComboBox>
#include <QFileInfo>
#include <QLineEdit>
#include <QListWidget>
#include <QThreadPool>
#include <QToolButton>
#include <QVBoxLayout>

class SceneFinder : public QWidget {
 QLineEdit *query = new QLineEdit;
 QComboBox *mode = new QComboBox;
 QListWidget *hits = new QListWidget;
 QStringList recent, order;
 QHash<QString,QString> labels;
 QString program, preview;
 QThreadPool worker;
 quint64 serial=0;
 static QString remember(SceneGraph &g, obs_source_t *s) {
  QString id=QString::fromUtf8(obs_source_get_uuid(s));
  g.names[id]=QString::fromUtf8(obs_source_get_name(s));
  return id;
 }
 struct Links { SceneGraph *g; QString parent; QSet<QString> *visited; };
 static bool visit(obs_scene_t *,obs_sceneitem_t *item,void *param) {
  auto ctx=*static_cast<Links*>(param);
  auto *s=obs_sceneitem_get_source(item);
  if(!s)return true;
  auto id=remember(*ctx.g,s);
  ctx.g->parents[id].insert(ctx.parent);
  if(obs_sceneitem_is_group(item)&&!ctx.visited->contains(id)){
   ctx.visited->insert(id);ctx.parent=id;
   obs_sceneitem_group_enum_items(item,visit,&ctx);
  }
  return true;
 }
 static SceneGraph snapshot() {
  SceneGraph g;
  obs_enum_sources([](void *data,obs_source_t *s){
   auto &g=*static_cast<SceneGraph*>(data);
   if(obs_source_get_type(s)!=OBS_SOURCE_TYPE_INPUT||obs_source_is_group(s)||obs_source_is_scene(s))return true;
   auto id=remember(g,s);
   if(!obs_source_active(s)&&!obs_source_showing(s))g.inputs.insert(id);
   const QString type=QString::fromUtf8(obs_source_get_unversioned_id(s));
   OBSDataAutoRelease settings=obs_source_get_settings(s);
   auto add=[&](const QString &path){
    if(!path.isEmpty()&&!path.contains("://"))g.paths[id].append(path);
   };
   if(type=="ffmpeg_source"&&obs_data_get_bool(settings,"is_local_file"))add(obs_data_get_string(settings,"local_file"));
   if(type=="image_source")add(obs_data_get_string(settings,"file"));
   if(type=="vlc_source"||type=="slideshow"){
    OBSDataArrayAutoRelease files=obs_data_get_array(settings,type=="vlc_source"?"playlist":"files");
    for(size_t i=0;i<obs_data_array_count(files);++i){
     OBSDataAutoRelease row=obs_data_array_item(files,i);
     add(obs_data_get_string(row,"value"));
    }
   }
   return true;
  },&g);
  QSet<QString> visited;
  for(const auto &cv:ObsBridge::get()->liveCanvases())for(const auto &scene:cv.scenes){
   OBSSourceAutoRelease s=obs_get_source_by_uuid(scene.uuid.toUtf8().constData());
   if(!s)continue;
   auto id=remember(g,s);g.scenes.insert(id);
   Links ctx{&g,id,&visited};
   if(auto *sc=obs_scene_from_source(s))obs_scene_enum_items(sc,visit,&ctx);
  }
  return g;
 }
 void filter(){
  const auto q=query->text().trimmed();
  hits->setVisible(mode->currentIndex()!=0||!q.isEmpty());
  for(int i=0;i<hits->count();++i){
   auto *r=hits->item(i);r->setHidden(!r->text().contains(q,Qt::CaseInsensitive));
  }
 }
 void refresh(){
  const int which=mode->currentIndex();
  auto *b=ObsBridge::get();
  const auto ticket=++serial;
  hits->clear();worker.clear();
  if(!b||!b->sceneOperationsReady())return;
  if(which<3){
   if(which==0&&query->text().trimmed().isEmpty()){hits->hide();return;}
   for(const auto &id:which==2?recent:order){
    bool star=b->favorites.contains(id);
    if((which==1&&!star)||!labels.contains(id))continue;
    auto *r=new QListWidgetItem((star?QString("★ "):QString())+labels.value(id)+
     (id==program?"  ● PGM":id==preview?"  ◉ PVW":""),hits);
    r->setData(Qt::UserRole,id);
   }
   filter();return;
  }
  hits->show();hits->addItem("검사 중…");
  auto graph=snapshot();
  const auto generation=b->collectionGeneration();
  worker.start([this,graph=std::move(graph),which,ticket,generation]{
   QStringList lines;
   for(auto it=graph.names.cbegin();it!=graph.names.cend();++it){
    if(which==4){
     if(graph.unused(it.key()))lines.append(it.value());
     continue;
    }
    if(which==3&&!graph.parents.contains(it.key()))continue;
    if(which==5&&!graph.paths.contains(it.key()))continue;
    auto scenes=graph.affected(it.key());
    auto line=it.value()+" → "+(scenes.isEmpty()?QString("참조 장면 없음"):scenes.join(", "));
    if(which==3)lines.append(line);
    else for(const auto &path:graph.paths.value(it.key()))
     if(!QFileInfo::exists(path))lines.append(line+" · "+path);
   }
   lines.sort(Qt::CaseInsensitive);
   QMetaObject::invokeMethod(this,[this,ticket,generation,lines]{
    auto *b=ObsBridge::get();
    if(ticket!=serial||!b||!b->sceneOperationsReady()||generation!=b->collectionGeneration())return;
    hits->clear();
    if(lines.isEmpty())hits->addItem("해당 항목 없음");
    for(const auto &line:lines)(new QListWidgetItem(line,hits))->setToolTip(line);
    filter();
   },Qt::QueuedConnection);
  });
 }
public:
 SceneFinder(){
  worker.setMaxThreadCount(1);
  auto *col=new QVBoxLayout(this);col->setContentsMargins(0,0,0,0);
  auto *bar=new QHBoxLayout;col->addLayout(bar);
  mode->addItems({"장면","즐겨찾기","최근 송출","참조 관계","미사용 후보","파일 누락"});
  query->setPlaceholderText("검색");query->setClearButtonEnabled(true);
  auto *scan=new QToolButton;scan->setText("↻");scan->setToolTip("현재 장면 구성 다시 검사");
  bar->addWidget(mode);bar->addWidget(query,1);bar->addWidget(scan);
  hits->setMaximumHeight(160);hits->setWordWrap(true);hits->hide();col->addWidget(hits);
  hits->setToolTip("장면은 더블 클릭으로 선택합니다. 검사 결과는 ↻ 버튼으로 갱신하세요.");
  connect(scan,&QToolButton::clicked,this,[this]{refresh();});
  connect(mode,&QComboBox::currentIndexChanged,this,[this]{query->clear();refresh();});
  connect(query,&QLineEdit::textChanged,this,[this]{
   if(mode->currentIndex()==0&&(!hits->count()||query->text().trimmed().isEmpty()))refresh();else filter();
  });
  connect(hits,&QListWidget::itemActivated,this,[](QListWidgetItem *r){
   auto id=r->data(Qt::UserRole).toString();
   auto *b=ObsBridge::get();
   if(!id.isEmpty()&&b&&b->sceneOperationsReady())b->switchToScene(id);
  });
 }
 ~SceneFinder() override {worker.clear();worker.waitForDone();}
 void reset(){
  ++serial;labels.clear();order.clear();recent.clear();program.clear();preview.clear();hits->clear();
  mode->setCurrentIndex(0);query->clear();hits->hide();
 }
 void indexScenes(const std::vector<RowPlan> &plan){
  order.clear();labels.clear();
  for(const auto &r:plan)if(r.kind==RowPlan::Scene){order.append(r.uuid);labels.insert(r.uuid,r.name);}
  if(mode->currentIndex()<3)refresh();
  else {++serial;hits->clear();hits->addItem("구성 변경 · ↻ 다시 검사");}
 }
 void renameScene(const QString &id,const QString &name){
  if(labels.contains(id))labels[id]=name;
  if(mode->currentIndex()<3)refresh();
 }
 void state(const QString &pgm,const QString &pvw){
  if(program==pgm&&preview==pvw)return;
  const auto oldPgm=program,oldPvw=preview;
  program=pgm;preview=pvw;
  if(!pgm.isEmpty()){recent.removeAll(pgm);recent.prepend(pgm);if(recent.size()>20)recent.removeLast();}
  if(mode->currentIndex()==2){refresh();return;}
  if(mode->currentIndex()>2)return;
  auto *b=ObsBridge::get();
  if(!b)return;
  for(int i=0;i<hits->count();++i){
   auto *r=hits->item(i);
   auto id=r->data(Qt::UserRole).toString();
   if(id!=pgm&&id!=pvw&&id!=oldPgm&&id!=oldPvw)continue;
   r->setText((b->favorites.contains(id)?QString("★ "):QString())+labels.value(id)+
              (id==pgm?"  ● PGM":id==pvw?"  ◉ PVW":""));
   r->setHidden(!r->text().contains(query->text().trimmed(),Qt::CaseInsensitive));
  }
 }
 void toggle(const QString &id){
  auto *b=ObsBridge::get();if(!b||!b->sceneOperationsReady())return;
  if(!b->favorites.remove(id))b->favorites.insert(id);
  b->markDirty();if(mode->currentIndex()<3)refresh();
 }
};
