struct NodeInfo{unsigned id,maxIn,maxOut;uint64_t change;unsigned ins,outs;int state;const char*error;const Dict*props;W params;unsigned nparams;};
struct NodeEvents{unsigned version;void(*info)(W,const NodeInfo*);void(*param)();};
extern "C" {
W pw_registry_bind(W,unsigned,const char*,unsigned,size_t);
int pw_node_add_listener(W,W,const NodeEvents*,W);
void pw_proxy_destroy(W);
void gtk_combo_box_text_remove_all(W);
void gtk_range_set_range(W,double,double);
void gtk_range_set_increments(W,double,double);
}
W loop,ctx,core,reg;
struct Source{S name,desc;U64 serial=0;int card=-1;unsigned id=0;};
struct Node{Source item;W proxy=nullptr;alignas(16) char hook[256]{};};
map<unsigned,Node> nodes;
S prop(const Dict*d,const char*k){
 if(d)for(unsigned j=0;j<d->n;j++)if(d->items[j].k&&!strcmp(k,d->items[j].k)&&d->items[j].v)return d->items[j].v;
 return "";
}
void details(W arg,const NodeInfo*info){
 if(!info||!info->props)return;
 auto&x=static_cast<Node*>(arg)->item;
 for(auto k:{"api.alsa.pcm.card","alsa.card","api.alsa.card"}){
 S s=prop(info->props,k);if(s.empty()||s.size()>3||s.find_first_not_of("0123456789")!=S::npos)continue;
 x.card=stoi(s);break;}
}
NodeEvents ne{0,details,nullptr};
void add(W,unsigned id,unsigned,const char*type,unsigned version,const Dict*d){
 if(!d||strcmp(type,"PipeWire:Interface:Node")||prop(d,"media.class")!="Audio/Source")return;
 S name=prop(d,"node.name"),desc=prop(d,"node.description");
 if(name=="maono_link_linux"){published=id;return;}
 if(name.empty()||name=="dm30_studio"||name.find(".monitor")!=S::npos||prop(d,"node.virtual")=="true")return;
 auto seq=strtoull(prop(d,"object.serial").c_str(),nullptr,10);if(!seq)return;
 auto&n=nodes[id];n.item={name,desc.empty()?name:desc,seq,-1,id};
 NodeInfo info{};info.props=d;details(&n,&info);
 if(reg&&name.rfind("alsa_input.",0)==0){
 n.proxy=pw_registry_bind(reg,id,type,min(3u,version),0);
 if(n.proxy)pw_node_add_listener(n.proxy,n.hook,&ne,&n);}
}
void del(W,unsigned id){
 if(device==id)device=0;if(published==id)published=0;
 auto it=nodes.find(id);
 if(it!=nodes.end()){if(it->second.proxy)pw_proxy_destroy(it->second.proxy);nodes.erase(it);}
}
vector<Source> snapshot(){
 vector<Source> v;if(!loop||!reg)return v;pw_thread_loop_lock(loop);
 for(auto &kv:nodes)v.push_back(kv.second.item);
 pw_thread_loop_unlock(loop);
 sort(v.begin(),v.end(),[](auto&a,auto&b){return a.name<b.name;});return v;
}
