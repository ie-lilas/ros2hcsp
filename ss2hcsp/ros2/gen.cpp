#include <bits/stdc++.h>
#include <format>

using namespace std;

#define TIME_STEP 1
#define INF 65535

enum CallbackType { TIMER, TOPIC, SERVER, CLIENT };
enum CallbackGroupType { EXCLUSIVE, REENTRANT };

struct Callback;
struct CallbackGroup;
struct Topic;
struct SingleThreadedExecutor;
struct MultiThreadedExecutor;
struct Timer;
struct Buffer;
struct Node;
struct Service;
struct Physical;

string callback_group_type_to_string(CallbackGroupType type) {
    switch (type) {
    case CallbackGroupType::EXCLUSIVE:
        return "EXCLUSIVE";
    case CallbackGroupType::REENTRANT:
        return "REENTRANT";
    default:
        assert(false);
    }
}

int callback_type_to_int(CallbackType type) {
    switch (type) {
    case CallbackType::TIMER:
        return 1;
    case CallbackType::TOPIC:
        return 2;
    case CallbackType::SERVER:
        return 3;
    case CallbackType::CLIENT:
        return 4;
    default:
        assert(false);
    }
}

int inbuffer_id = 0;
int outbuffer_id = 0;
int callback_id = 0;
int timer_id = 0;
int executor_id = 0;
int topic_id = 0;
int channel_id = 0;
int physical_id = 0;

unordered_map<string, Node*> node_mp;
unordered_map<string, Callback*> callback_mp;
unordered_map<string, Timer*> timer_mp;
unordered_map<string, Topic*> topic_mp;
unordered_map<string, Service*> service_mp;
unordered_map<string, SingleThreadedExecutor*> single_threaded_executor_mp;
unordered_map<string, MultiThreadedExecutor*> multi_threaded_executor_mp;
unordered_map<string, CallbackGroup*> callback_group_mp;
unordered_map<string, Physical*> physical_mp;

struct Callback {
    int id;
    string name;
    int type;
    CallbackGroup* callback_group;
    int executor_id;
    int calculate_delay; // only for reentrant callback in MultiThreaded Executor

    Callback() : id(0), name("NULL"), type(0), callback_group(nullptr), executor_id(0) {}

    Callback(string name, CallbackType type) {
        assert(callback_mp.count(name) == 0); // 检查回调函数名是否存在
        this->id = ++callback_id;
        this->name = name;
        this->type = callback_type_to_int(type);
        this->callback_group = nullptr;
        callback_mp[this->name] = this;
    }

    Callback* set_calculate_delay(int delay) {
        this->calculate_delay = delay;
        return this;
    }
};

struct CallbackGroup {
    int id;
    string name;
    string type;
    vector<Callback*> callbacks;
    Node* node;

    CallbackGroup() :id(0), name("NULL"), type("NULL"), callbacks(vector<Callback*>{}) {}

    CallbackGroup(string name, CallbackGroupType type) {
        assert(callback_group_mp.count(name) == 0);
        this->id = -1;
        this->name = name;
        this->type = callback_group_type_to_string(type);
        this->callbacks = vector<Callback*>{};
        callback_group_mp[name] = this;
    }

    CallbackGroup* add_callback(Callback* callback) {
        this->callbacks.push_back(callback);
        return this;
    }
};

struct Timer {
    int id;
    string name;
    int period, jitter;
    int time_step;
    Callback* callback;

    Timer(string name, int period, int jitter) {
        assert(timer_mp.count(name) == 0);
        this->id = ++timer_id;
        this->name = name;
        this->period = period;
        this->jitter = jitter;
        this->time_step = TIME_STEP;
        timer_mp[name] = this;
    }

    Timer* bundle_callback(Callback* callback) {
        this->callback = callback;
        return this;
    }
};

struct Publisher {
    string name;
    Node* node;
    int buffer_size;
    int transmission_delay;
    vector<int> channel_list;
};

struct Subscriber {
    string name;
    Callback* callback;
    int buffer_size;
};

struct Channel {
    int delay;
    int jitter;
};

struct Topic {
    int id;
    string name;
    vector<Publisher*> publishers;
    vector<Subscriber*> subscribers;
    unordered_map<Node*, unordered_map<Node*, Channel>> channel_mp;

    Topic(string name) {
        assert(topic_mp.count(name) == 0);
        this->id = ++topic_id;
        this->name = name;
        this->publishers = vector<Publisher*>{};
        this->subscribers = vector<Subscriber*>{};
        this->channel_mp = unordered_map<Node*, unordered_map<Node*, Channel>>{};
        topic_mp[name] = this;
    }

    Topic* add_publisher(string name, Node* node, int buffer_size, int transmission_delay = 0) {
        Publisher* publisher = new Publisher();
        publisher->name = name;
        publisher->node = node;
        publisher->buffer_size = buffer_size;
        publisher->transmission_delay = transmission_delay;
        this->publishers.push_back(publisher);
        return this;
    }

    Topic* add_subscriber(string name, Callback* callback, int buffer_size) {
        Subscriber* subscriber = new Subscriber();
        subscriber->name = name;
        subscriber->callback = callback;
        subscriber->buffer_size = buffer_size;
        this->subscribers.push_back(subscriber);
        return this;
    }

    Topic* set_channel_properties(Node* from, Node* to, int delay, int jitter = 0) {
        this->channel_mp[from][to] = { delay,jitter };
        return this;
    }
};

struct ServiceInfo {
    Callback* request;
    int request_buffer_size;
    int transmission_delay;
    Callback* response;
    int response_buffer_size;
};

struct Service {
    string name;
    Callback* server;
    int server_transmission_delay;
    int server_inbuffer_size;
    int server_outbuffer_size;
    vector<ServiceInfo*> clients;
    unordered_map<Node*, unordered_map<Node*, Channel>> channel_mp;

    Service(string name) {
        assert(service_mp.count(name) == 0);
        this->name = name;
        service_mp[name] = this;
    }

    Service* set_server(Callback* callback, // 绑定的 Server Callback
        int transmission_delay,             // 发送响应数据传输延迟
        int inbuffer_size,                  // InBuffer 大小
        int outbuffer_size = INF            // OutBuffer 大小
    ) {
        this->server = callback;
        this->server_transmission_delay = transmission_delay;
        this->server_inbuffer_size = inbuffer_size;
        this->server_outbuffer_size = outbuffer_size;
        return this;
    }

    Service* add_client(
        Callback* request,          // 发送请求的回调函数
        int request_buffer_size,    // 发送请求数据的 OutBuffer 大小
        int transmission_delay,     // 发送请求数据的传输延迟
        Callback* response,         // 接收响应的回调函数
        int response_buffer_size    // 接收请求
    ) {
        ServiceInfo* p = new ServiceInfo();
        p->request = request;
        p->request_buffer_size = request_buffer_size;
        p->transmission_delay = transmission_delay;
        p->response = response;
        p->response_buffer_size = response_buffer_size;
        this->clients.push_back(p);
        return this;
    }

    Service* set_channel_properties(Node* from, Node* to, int delay, int jitter = 0) {
        this->channel_mp[from][to] = { delay,jitter };
        return this;
    }
};

struct Node {
    string name;
    vector<CallbackGroup*> callback_groups;

    Node(string name) {
        assert(node_mp.count(name) == 0);
        this->name = name;
        this->callback_groups = vector<CallbackGroup*>{};
        node_mp[name] = this;
    }

    Node* add_callback_group(CallbackGroup* callback_group) {
        callback_group->node = this;
        this->callback_groups.push_back(callback_group);
        return this;
    }
};

struct MultiThreadedExecutor {
    int id;
    string name;
    int thread_cnt;
    vector<CallbackGroup*> callback_groups;

    MultiThreadedExecutor(string name, int thread_cnt, vector<CallbackGroup*> callback_groups) {
        assert(multi_threaded_executor_mp.count(name) == 0);
        this->id = ++executor_id;
        this->name = name;
        this->thread_cnt = thread_cnt;
        this->callback_groups = callback_groups;
        int callback_group_id = 0;
        for (auto callback_group : this->callback_groups) {
            callback_group->id = ++callback_group_id;
            for (auto& callback : callback_group->callbacks) {
                callback->executor_id = this->id;
                callback->callback_group = callback_group;
            }
        }
        multi_threaded_executor_mp[name] = this;
    }

    MultiThreadedExecutor(string name, int thread_cnt, vector<Node*> nodes) {
        assert(multi_threaded_executor_mp.count(name) == 0);
        this->id = ++executor_id;
        this->name = name;
        this->thread_cnt = thread_cnt;
        for (auto node : nodes)
            for (auto callback_group : node->callback_groups)
                this->callback_groups.push_back(callback_group);
        int callback_group_id = 0;
        for (auto callback_group : this->callback_groups) {
            callback_group->id = ++callback_group_id;
            for (auto& callback : callback_group->callbacks) {
                callback->executor_id = this->id;
                callback->callback_group = callback_group;
            }
        }
        multi_threaded_executor_mp[name] = this;
    }
};

struct SingleThreadedExecutor {
    int id;
    string name;
    vector<Node*> nodes;

    SingleThreadedExecutor(string name, vector<Node*> nodes) {
        assert(single_threaded_executor_mp.count(name) == 0);
        this->id = ++executor_id;
        this->name = name;
        this->nodes = nodes;
        for (auto node : nodes) {
            for (auto callback_group : node->callback_groups) {
                callback_group->id = 0;
                for (auto callback : callback_group->callbacks) {
                    callback->executor_id = this->id;
                    callback->callback_group = callback_group;
                }
            }
        }
        single_threaded_executor_mp[name] = this;
    }
};

struct Physical {
    string name;

    Physical(string name) {
        this->name = name;
        physical_mp[name] = this;
    }
};


string s;
ofstream fout;
ifstream fin;

vector<string> exclusive_callback;
vector<string> reentrant_callback;
vector<string> physical_module;

vector<string> timer_sentense;
vector<string> inbuffer_sentense;
vector<string> callback_sentense;
vector<string> outbuffer_sentense;
vector<string> channel_sentense;
vector<string> executor_sentense;
vector<string> constructor_sentense;
vector<string> physical_sentense;
vector<string> all_sentense;

unordered_map<string, Topic> mp_topic;

string sentense;

void output_template() {
    // constructor
    for (auto [name, node] : node_mp) {
        sentense = std::format(
            "{}_constructor = {}_constructor()",
            name, name
        );
        constructor_sentense.push_back(sentense);
    }
    // timer
    for (auto [name, timer] : timer_mp) {
        sentense = std::format(
            "# timer:{} id:{} period:{} jitter:{}",
            timer->name, timer->id, timer->period, timer->jitter
        );
        timer_sentense.push_back(sentense);
        sentense = std::format(
            "{} = Timer(${},${},${},${})",
            timer->name, timer->id, timer->period, timer->jitter, timer->time_step
        );
        timer_sentense.push_back(sentense);
        sentense = std::format(
            "# InBuffer of timer:{} callback:{}",
            timer->name, timer->callback->name
        );
        inbuffer_sentense.push_back(sentense);
        sentense = std::format(
            "{}_timerbuffer = InBuffer(${},${},${},${},${},${},$1)",
            timer->name, ++inbuffer_id, timer->callback->executor_id, timer->callback->id, timer->callback->type, timer->callback->callback_group->id, timer->id
        );
        inbuffer_sentense.push_back(sentense);

    }
    // callback --> id type executor_id callback_group_id callback_group_type
    for (auto [name, callback] : callback_mp) {
        if (callback->callback_group->type == "EXCLUSIVE") {
            sentense = std::format(
                "{} = {}(${},${},${},${},$\"{}\")",
                callback->name, callback->name, callback->id, callback->type, callback->executor_id, callback->callback_group->id, callback->callback_group->type
            );
        }
        else {
            sentense = std::format(
                "{} = {}(${},${},${},${},$\"{}\",${})",
                callback->name, callback->name, callback->id, callback->type, callback->executor_id, callback->callback_group->id, callback->callback_group->type, callback->calculate_delay
            );
        }
        callback_sentense.push_back(sentense);
    }
    // topic
    for (const auto& [name, topic] : topic_mp) {
        unordered_map<Publisher*, int> publisher_to_outbuffer;
        unordered_map<Subscriber*, int> subscriber_to_inbuffer;
        for (auto pub : topic->publishers) publisher_to_outbuffer[pub] = ++outbuffer_id;
        for (auto sub : topic->subscribers) subscriber_to_inbuffer[sub] = ++inbuffer_id;
        channel_sentense.push_back(std::format("# ----- topic:{} channel begin -----", name));
        // channel --> id,propagation_delay,jitter,from,to
        for (auto& pub : topic->publishers) {
            auto& channel_list = pub->channel_list;
            for (auto sub : topic->subscribers) {
                Node* nodeA = pub->node, * nodeB = sub->callback->callback_group->node;
                int delay = 0, jitter = 0;
                if (!(topic->channel_mp.count(nodeA) == 0 || topic->channel_mp[nodeA].count(nodeB) == 0)) {
                    delay = topic->channel_mp[nodeA][nodeB].delay;
                    jitter = topic->channel_mp[nodeA][nodeB].jitter;
                }
                sentense = std::format(
                    "channel_{} = Channel(${},${},${},${},${})",
                    ++channel_id, channel_id, delay, jitter,
                    publisher_to_outbuffer[pub], subscriber_to_inbuffer[sub]
                );
                channel_sentense.push_back(sentense);
                channel_list.push_back(channel_id);
            }
        }
        channel_sentense.push_back(std::format("# ----- topic:{} channel end -------", name));
        // outbuffer --> id, callback_id,channel_list,buffer_size,transmission_delay
        for (auto pub : topic->publishers) {
            auto [name, node, buffer_size, transmission_delay, channels] = *pub;
            string channel_list = "[";
            for (int i = 0;i < channels.size();++i) {
                channel_list += std::format("{}", channels[i]);
                if (i != channels.size() - 1)
                    channel_list += ",";
            }
            channel_list += "]";
            sentense = std::format(
                "{}_publisher = OutBuffer(${},${},${},${})",
                name, publisher_to_outbuffer[pub],
                channel_list, buffer_size, transmission_delay
            );
            outbuffer_sentense.push_back(sentense);
        }
        // inbuffer --> id executor_id callback_id callback_type, callback_group_id, timer_id, buffer_size
        for (auto sub : topic->subscribers) {
            auto [name, callback, buffer_size] = *sub;
            sentense = std::format(
                "{}_subscriber = InBuffer(${},${},${},${},${},$0,${})",
                name, subscriber_to_inbuffer[sub],
                callback->executor_id, callback->id, callback->type,
                callback->callback_group->id, buffer_size
            );
            inbuffer_sentense.push_back(sentense);
        }
    }
    // service
    for (auto& [name, service] : service_mp) {
        int server_inbuffer_id = ++inbuffer_id;
        int server_outbuffer_id = ++outbuffer_id;
        sentense = std::format(
            "{}_inbuffer = InBuffer(${},${},${},${},${},$0,${})",
            service->name, server_inbuffer_id, service->server->executor_id, service->server->id,
            service->server->type, service->server->callback_group->id, service->server_inbuffer_size
        );
        inbuffer_sentense.push_back(sentense);
        sentense = std::format(
            "{}_outbuffer = OutBuffer(${},$[],${},${})", // 因为只进行单播，所以不用填充 channel_list
            service->name, server_outbuffer_id, service->server_outbuffer_size, service->server_transmission_delay
        );
        outbuffer_sentense.push_back(sentense);
        int delay, jitter;
        Node* nodeA, * nodeB;
        for (auto info : service->clients) {
            auto [request_cb, outbuffer_size, transmission_delay, response_cb, inbuffer_size] = *info;
            // request --> server outbuffer
            sentense = std::format(
                "{}_req_{} = OutBuffer(${},$[{}],${},${})",
                request_cb->name, service->name, ++outbuffer_id, ++channel_id, outbuffer_size, transmission_delay
            );
            outbuffer_sentense.push_back(sentense);
            // request --> server channel
            nodeA = request_cb->callback_group->node;
            nodeB = service->server->callback_group->node;
            delay = jitter = 0;
            if (!(service->channel_mp.count(nodeA) == 0 || service->channel_mp[nodeA].count(nodeB) == 0)) {
                delay = service->channel_mp[nodeA][nodeB].delay;
                jitter = service->channel_mp[nodeA][nodeB].jitter;
            }
            sentense = std::format(
                "channel_{} = Channel(${},${},${},${},${})",
                channel_id, channel_id, delay, jitter, outbuffer_id, server_inbuffer_id
            );
            channel_sentense.push_back(sentense);
            // server --> response inbuffer
            sentense = std::format(
                "{}_res_{} = InBuffer(${},${},${},${},${},$0,${})",
                service->name, response_cb->name, ++inbuffer_id, response_cb->executor_id, response_cb->id, response_cb->type, response_cb->callback_group->id, inbuffer_size
            );
            inbuffer_sentense.push_back(sentense);
            // server --> response channel
            nodeA = service->server->callback_group->node;
            nodeB = response_cb->callback_group->node;
            delay = jitter = 0;
            if (!(service->channel_mp.count(nodeA) == 0 || service->channel_mp[nodeA].count(nodeB) == 0)) {
                delay = service->channel_mp[nodeA][nodeB].delay;
                jitter = service->channel_mp[nodeA][nodeB].jitter;
            }
            sentense = std::format(
                "channel_{} = Channel(${},${},${},${},${})",
                ++channel_id, channel_id, delay, jitter, server_outbuffer_id, inbuffer_id
            );
            channel_sentense.push_back(sentense);
        }
    }
    // single executor --> id
    for (auto [name, executor] : single_threaded_executor_mp) {
        sentense = std::format(
            "{} = SingleThreadedExecutor(${})",
            executor->name, executor->id
        );
        executor_sentense.push_back(sentense);
    }
    // multi executor --> id thread_cnt callback_group_list
    for (auto [name, executor] : multi_threaded_executor_mp) {
        string callback_group_sentense = "[";
        for (int i = 0;i < executor->callback_groups.size();++i) {
            auto callback_group = executor->callback_groups[i];
            callback_group_sentense += std::format(
                "{{group_id:{},group_type:\"{}\"}}",
                callback_group->id, callback_group->type
            );
            if (i != executor->callback_groups.size() - 1)
                callback_group_sentense += ",";
        }
        callback_group_sentense += "]";

        sentense = std::format(
            "{} = MultiThreadedExecutor(${},${},${})",
            executor->name, executor->id, executor->thread_cnt, callback_group_sentense
        );
        executor_sentense.push_back(sentense);
    }
    // Physical
    for (auto [name, physical] : physical_mp) {
        sentense = std::format(
            "{} = {}(${})",
            name, name, ++physical_id
        );
        physical_sentense.push_back(sentense);
    }

    all_sentense.push_back("## ---------- Timer ----------------------");
    all_sentense.push_back("## Timer(id, period, jitter, time_step)");
    for (auto sentense : timer_sentense) all_sentense.push_back(sentense);
    all_sentense.push_back("## ---------- InBuffer -------------------");
    all_sentense.push_back("## InBuffer(id, executor_id, callback_id, callback_type, callback_group_id, timer_id, buffer_size)");
    for (auto sentense : inbuffer_sentense) all_sentense.push_back(sentense);
    all_sentense.push_back("## ---------- OutBuffer ------------------");
    all_sentense.push_back("## OutBuffer(id, channel_list, buffer_size, transmission_delay)");
    for (auto sentense : outbuffer_sentense) all_sentense.push_back(sentense);
    all_sentense.push_back("## ---------- Channel --------------------");
    all_sentense.push_back("## Channel(id, delay, jitter, from, to)");
    for (auto sentense : channel_sentense) all_sentense.push_back(sentense);
    all_sentense.push_back("## ---------- Executor -------------------");
    all_sentense.push_back("## SingleThreadedExecutor(id)");
    all_sentense.push_back("## MultiThreadExecutor(id, thread_cnt, callback_group_list)");
    for (auto sentense : executor_sentense) all_sentense.push_back(sentense);
    all_sentense.push_back("## ---------- Callback -------------------");
    all_sentense.push_back("## ExclusiveCallback(id, type, executor_id, callback_group_id, callback_group_type)");
    all_sentense.push_back("## ReentrantCallback(id, type, executor_id, callback_group_id, callback_group_type, calculate_delay)");
    for (auto sentense : callback_sentense) all_sentense.push_back(sentense);
    all_sentense.push_back("## ---------- Node Constructor -----------");
    for (auto sentense : constructor_sentense) all_sentense.push_back(sentense);
    if (physical_sentense.size() > 0) {
        all_sentense.push_back("## ---------- Physical -------------------");
        for (auto sentense : physical_sentense) all_sentense.push_back(sentense);
    }

    for (int i = 0;i < all_sentense.size();++i) {
        fout << "  " << all_sentense[i];
        if (i != all_sentense.size() - 1 && all_sentense[i][0] != '#')
            fout << " ||";
        fout << endl;
    }
}

void transfer_file(string path) {
    fin.open(path, ios::in);
    while (getline(fin, s))fout << s << endl;
    fout << endl;
    fin.close();
}

void output_default_template() {
    fout << "%type: module\n" << endl;
    transfer_file("./hcsp_module/timer.hcsp");
    transfer_file("./hcsp_module/inbuffer.hcsp");
    transfer_file("./hcsp_module/outbuffer.hcsp");
    transfer_file("./hcsp_module/channel.hcsp");
    transfer_file("./hcsp_module/system_time.hcsp");
    if (single_threaded_executor_mp.size() > 0)
        transfer_file("./hcsp_module/single_threaded_executor.hcsp");
    if (multi_threaded_executor_mp.size() > 0)
        transfer_file("./hcsp_module/multi_threaded_executor.hcsp");

    fin.open("./hcsp_module/exclusive_callback.hcsp", ios::in);
    while (getline(fin, s)) exclusive_callback.push_back(s);
    fin.close();
    fin.open("./hcsp_module/reentrant_callback.hcsp", ios::in);
    while (getline(fin, s)) reentrant_callback.push_back(s);
    fin.close();
    fin.open("./hcsp_module/physical.hcsp", ios::in);
    while (getline(fin, s)) physical_module.push_back(s);
    fin.close();

    // callback template
    for (auto [name, callback] : callback_mp) {
        if (callback->callback_group->type == "EXCLUSIVE") {
            exclusive_callback[0] = "module " + callback->name + "(";
            for (auto s : exclusive_callback) fout << s << endl;
            fout << endl;
        }
        else {
            reentrant_callback[0] = "module " + callback->name + "(";
            for (auto s : reentrant_callback) fout << s << endl;
            fout << endl;
        }
    }
    // node constructor
    for (auto [name, node] : node_mp) {
        fout << "module " + node->name + "_constructor():" << endl;
        fout << "  begin" << endl;
        fout << "    # your node contructor code" << endl;
        fout << "  end" << endl;
        fout << "endmodule" << endl;
        fout << endl;
    }
    for (auto [name, phy] : physical_mp) {
        physical_module[0] = "module " + name + "(";
        for (auto s : physical_module) fout << s << endl;
        fout << endl;
    }

    fout << "system" << endl;
    fout << "  SystemTime = SystemTime() ||" << endl;
    output_template();
    fout << "endsystem" << endl;
    fout << endl;
    fout << "# 创建/删除信道/定时器：" << endl;
    fout << "# 创建 Timer --> start_timer[timer_id]!" << endl;
    fout << "# 暂停/删除 Timer --> stop_timer[timer_id]!" << endl;
    fout << "# 创建 Publisher --> create_pub[outbuffer_id]!" << endl;
    fout << "# 删除 Publisher --> destory_pub[outbuffer_id]!" << endl;
    fout << "# 创建 Subscriber --> create_sub[inbuffer_id]!" << endl;
    fout << "# 删除 Subscriber --> destory_sub[inbuffer_id]!" << endl;
    fout << "# Topic 发送数据：" << endl;
    fout << "# publish[outbuffer_id]!{data:...,broadcast:...} 只有data会被发送到目标 InBuffer" << endl;
}

void build() {
    fout.open("./hcsp", ios::out);
    output_default_template();
    fout.close();
}

signed main() {
    // 创建 Callback
    Callback* reqPath = new Callback("ReqPath", CallbackType::TIMER);
    Callback* genPath = new Callback("GenPath", CallbackType::SERVER);
    Callback* setPath = new Callback("SetPath", CallbackType::CLIENT);
    Callback* setVel = new Callback("SetVel", CallbackType::TIMER);
    Callback* detectCollision = new Callback("DetectCollision", CallbackType::TOPIC);

    // 创建 CallbackGroup
    CallbackGroup* cbg1_1 = (new CallbackGroup("cbg1_1", CallbackGroupType::EXCLUSIVE))
        ->add_callback(setPath)
        ->add_callback(reqPath);
    CallbackGroup* cbg1_2 = (new CallbackGroup("cbg1_2", CallbackGroupType::EXCLUSIVE))
        ->add_callback(setVel);
    CallbackGroup* cbg2_1 = (new CallbackGroup("cbg2_1", CallbackGroupType::EXCLUSIVE))
        ->add_callback(genPath);
    CallbackGroup* cbg2_2 = (new CallbackGroup("cbg2_2", CallbackGroupType::REENTRANT))
        ->add_callback(detectCollision);

    // 创建 Node
    Node* robot = (new Node("robot"))
        ->add_callback_group(cbg1_1)
        ->add_callback_group(cbg1_2);
    Node* mapserver = (new Node("mapserver"))
        ->add_callback_group(cbg2_1)
        ->add_callback_group(cbg2_2);

    // 创建 Timer
    Timer* timer1 = (new Timer("timer1", 10, 1))
        ->bundle_callback(setVel);
    Timer* timer2 = (new Timer("reqTimer", 100, 0))
        ->bundle_callback(reqPath);

    // 创建 Topic
    Topic* topic = (new Topic("pos"))
        ->add_publisher("setVel", robot, 10, 1)
        ->add_subscriber("detectCollision", detectCollision, 10)
        ->set_channel_properties(robot, mapserver, 20, 3);
    // 创建 Service
    Service* service = (new Service("path"))
        ->set_server(genPath, 1, 10)
        ->add_client(reqPath, 10, 1, setPath, 10)
        ->set_channel_properties(robot, mapserver, 20, 3)
        ->set_channel_properties(mapserver, robot, 30, 5);

    // 创建 Physical
    Physical* phy = new Physical("phy");

    // 创建 Executor
    MultiThreadedExecutor* exec1 = new MultiThreadedExecutor("executor1", 2, { robot });
    MultiThreadedExecutor* exec2 = new MultiThreadedExecutor("executor2", 8, { mapserver });
    // 生成 hcsp 框架
    build();

    return 0;
}