#include <bits/stdc++.h>
using namespace std;
int main(){
    int n; cin>>n;
    vector<int> a(n);
    for(auto& x:a) cin>>x;
    int t; cin>>t;
    map<int,int> m;
    for(int i=0;i<n;i++){
        if(m.count(t-a[i])){ cout<<m[t-a[i]]<<" "<<i; return 0; }
        m[a[i]]=i;
    }
}
