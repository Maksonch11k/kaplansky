// Compare every path of a Fast5 six-column trie to the unmerged edge sequences.
#define DENSE_SAMPLE
#define ROUTE_SIX
#include "route.cpp"
#include <fstream>
#include <functional>
uint64_t nodes=0,transitions=0,leaves=0;
void visit(Explorer& en){
    if(en.g.n==10){leaves++;return;}
    nodes++;
    Explorer::VNode node;
    Explorer::Trie6 tree;
    en.make6(tree,node);
    vector<int> path;
    vector<bool> seen(node.next.size());
    function<void(int)> read=[&](int i){
        if(i<0||i>=int(tree.nodes.size())||tree.nodes[i].empty())throw runtime_error("invalid trie");
        for(auto e:tree.nodes[i]){
            path.push_back(e.i);
            if(path.size()>6)throw runtime_error("degree");
            if(e.leaf<0)read(e.to);
            else{
                int k=e.leaf;
                if(k>=int(node.next.size())||seen[k]||e.to!=-1)throw runtime_error("duplicate leaf");
                vector<pair<int,int>> pairs;
                for(int j=0;j<en.g.n;j++){
                    int m=node.next[k].d[j];
                    for(int h=0;h<m;h++)pairs.emplace_back(-m,j);
                }
                sort(pairs.begin(),pairs.end());
                if(pairs.size()!=path.size())throw runtime_error("length");
                for(size_t a=0;a<path.size();a++)if(path[a]!=pairs[a].second)throw runtime_error("sequence");
                seen[k]=true;
                transitions++;
            }
            path.pop_back();
        }
    };
    read(0);
    for(size_t j=0;j<seen.size();j++){
        if(!seen[j])throw runtime_error("missing child");
        en.g.enter(node.next[j].d);visit(en);en.g.pop();
    }
}
int main(int argc,char** argv){
    if(argc!=2)return 2;
    ifstream in(argv[1]);string code;
    int count=0;
    while(in>>code)if(code.size()==19){
        auto en=make_unique<Explorer>();
        en->sequence6=0;en->g.init(code);visit(*en);count++;
    }
    cout<<"six_roots="<<count<<" trie_nodes_checked="<<nodes<<" vectors="<<transitions<<" leaves="<<leaves<<endl;
    if(count!=127||leaves!=446309)return 1;
    cout<<"TRIE OK"<<endl;
}
