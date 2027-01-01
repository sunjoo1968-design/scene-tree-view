// SPDX-License-Identifier: GPL-2.0-or-later
#include "../src/scene_graph.h"
int main(){
 SceneGraph g;
 g.inputs={"file","free"};
 g.names={{"a","A"},{"b","B"},{"c","C"}};
 g.scenes={"a","b","c"};
 g.parents["file"]={"group","b"};
 g.parents["group"]={"a"};
 g.parents["a"]={"b","c"};
 g.parents["c"]={"a"};
 if(g.affected("file")!=QStringList{"A","B","C"})return 1;
 if(g.affected("a")!=QStringList{"B","C"})return 2;
 if(!g.unused("free")||g.unused("file")||g.unused("a"))return 3;
 for(int i=0;i<1000;i++){
  QString s=QString::number(i);
  g.names[s]=s;g.scenes.insert(s);
  g.parents[QString::number(i-1)].insert(s);
 }
 if(g.affected("-1").size()!=1000)return 4;
 return 0;
}
