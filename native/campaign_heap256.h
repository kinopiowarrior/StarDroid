// PC 447980 / 4476d0. A stable sort or the standard library heap algorithms
// can choose a different child on equal priorities. That changes which
// building takes the next job and can spend the town's last resources.
struct job256 {
    int type=0, priority=0, base=0, guard=-1, amount=1, kind=3, region=-1;
};
std::array<a_vector<job256>,8> jobs256;
static void campaign_push256(a_vector<job256>& q,job256 job) {
    // At capacity the PC overwrites the last leaf and then bubbles
    // the replacement up. An urgent request can still reach the head.
    if(q.size()==63)q.pop_back();
    size_t i=q.size();
    q.push_back(job);
    while(i>0) {
        const size_t parent=(i-1)/2;
        if(q[parent].priority>=job.priority)break;
        q[i]=q[parent];i=parent;
    }
    q[i]=job;
}
static void campaign_pop256(a_vector<job256>& q) {
    if(q.empty())return;
    auto last=q.back();
    q.pop_back();
    if(q.empty())return;
    size_t i=0;
    while(i*2+1<q.size()) {
        size_t child=i*2+1;
        if(child+1<q.size() && q[child].priority<=q[child+1].priority)++child;
        if(last.priority>=q[child].priority)break;
        q[i]=q[child];i=child;
    }
    q[i]=last;
}
