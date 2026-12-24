package main;

class Account {
    pub var balance: int;

    constructor(balance: int) {
        this.balance = balance;
    }

    pub fn withdraw(amount: int) {
        if amount > this.balance {
            throw "insufficient funds: ${amount} > ${this.balance}";
        }
        this.balance -= amount;
    }
}

fn pay(account: Account, amount: int) {
    account.withdraw(amount);
}

fn settle(amounts: Array<int>) {
    val account = Account(10);
    amounts.forEach(fn(amount: int) {
        pay(account, amount);
    });
}

// An uncaught throw says what was thrown and which functions were running
fn main() {
    println("before");
    settle([5, 20]);
    println("not reached");
}
