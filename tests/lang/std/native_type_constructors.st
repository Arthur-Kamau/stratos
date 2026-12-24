package main;
use concurrent;
use collections;

fn main() {
    val a = AtomicInt(5);
    a.add(2);
    println(a.load());
    val s = Semaphore(2);
    s.acquire();
    println(s.tryAcquire());
    println(s.tryAcquire());
    s.release();
    val rw = RWMutex();
    rw.rLock(); rw.rUnlock(); rw.lock(); rw.unlock();
    val once = Once();
    once.do(fn() { println("once"); });
    once.do(fn() { println("twice"); });
    val m = Mutex();
    m.lock(); println(m.tryLock()); m.unlock();
    val wg = WaitGroup();
    wg.add(1); wg.done(); wg.wait();
    val l = List<int>();
    l.add(1); l.add(2);
    println(l.size());
    val st = Set<string>();
    st.add("a"); st.add("a");
    println(st.size());
    val q = Queue<int>();
    q.enqueue(4); println(q.dequeue());
    val k = Stack<int>();
    k.push(7); println(k.pop());
    val mp = Map<string, int>();
    mp.put("a", 1); println(mp.size());
    val l2 = List();
    l2.add("x"); println(l2.size());
}
