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