#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_ORDERS 500
#define MAX_TRADES 500
#define LINE_SIZE 128

typedef enum { BUY, SELL } Side;

typedef struct {
    int id;
    Side side;
    int price_cents;
    int quantity;
    int active;
    unsigned long sequence;
} Order;

typedef struct {
    int buy_id;
    int sell_id;
    int price_cents;
    int quantity;
} Trade;

static Order orders[MAX_ORDERS];
static Trade trades[MAX_TRADES];
static int order_count = 0;
static int trade_count = 0;
static int next_id = 1;
static unsigned long next_sequence = 1;

static void print_price(int cents) {
    printf("%d.%02d", cents / 100, abs(cents % 100));
}

static int parse_price(const char *text, int *cents) {
    char extra;
    int dollars, fraction = 0;
    if (sscanf(text, "%d.%2d%c", &dollars, &fraction, &extra) != 2)
        return 0;
    if (dollars < 0 || fraction < 0 || fraction > 99)
        return 0;
    *cents = dollars * 100 + fraction;
    return 1;
}

static int find_order(int id) {
    for (int i = 0; i < order_count; i++)
        if (orders[i].id == id)
            return i;
    return -1;
}

static int best_opposing_order(Side incoming_side, int limit_price) {
    int best = -1;

    for (int i = 0; i < order_count; i++) {
        Order *candidate = &orders[i];
        if (!candidate->active || candidate->quantity <= 0)
            continue;
        if (candidate->side == incoming_side)
            continue;

        int crosses = incoming_side == BUY
            ? candidate->price_cents <= limit_price
            : candidate->price_cents >= limit_price;

        if (!crosses)
            continue;

        if (best == -1) {
            best = i;
            continue;
        }

        Order *current = &orders[best];
        int better_price = incoming_side == BUY
            ? candidate->price_cents < current->price_cents
            : candidate->price_cents > current->price_cents;

        if (better_price ||
            (candidate->price_cents == current->price_cents &&
             candidate->sequence < current->sequence))
            best = i;
    }
    return best;
}

static void record_trade(const Order *incoming, Order *resting, int quantity) {
    if (trade_count >= MAX_TRADES) {
        fprintf(stderr, "Trade history is full; trade not recorded.\\n");
        return;
    }

    Trade *t = &trades[trade_count++];
    t->buy_id = incoming->side == BUY ? incoming->id : resting->id;
    t->sell_id = incoming->side == SELL ? incoming->id : resting->id;
    t->price_cents = resting->price_cents;
    t->quantity = quantity;

    printf("TRADE: buy #%d / sell #%d | ", t->buy_id, t->sell_id);
    print_price(t->price_cents);
    printf(" x %d\\n", quantity);
}

static int submit_order(Side side, int price, int quantity) {
    if (order_count >= MAX_ORDERS || quantity <= 0 || price <= 0) {
        fprintf(stderr, "Cannot add order: invalid quantity/price or order limit reached.\\n");
        return 0;
    }

    Order incoming = {
        .id = next_id++,
        .side = side,
        .price_cents = price,
        .quantity = quantity,
        .active = 1,
        .sequence = next_sequence++
    };

    printf("Accepted %s order #%d: ", side == BUY ? "BUY" : "SELL", incoming.id);
    print_price(price);
    printf(" x %d\\n", quantity);

    while (incoming.quantity > 0) {
        int match_index = best_opposing_order(side, incoming.price_cents);
        if (match_index == -1)
            break;

        Order *resting = &orders[match_index];
        int traded = incoming.quantity < resting->quantity
            ? incoming.quantity : resting->quantity;

        record_trade(&incoming, resting, traded);
        incoming.quantity -= traded;
        resting->quantity -= traded;

        if (resting->quantity == 0)
            resting->active = 0;
    }

    if (incoming.quantity > 0) {
        orders[order_count++] = incoming;
        printf("Resting quantity: %d\\n", incoming.quantity);
    } else {
        printf("Order #%d fully filled.\\n", incoming.id);
    }

    return 1;
}

static void cancel_order(int id) {
    int index = find_order(id);
    if (index == -1 || !orders[index].active) {
        printf("Order #%d not found or already filled/cancelled.\\n", id);
        return;
    }
    orders[index].active = 0;
    printf("Cancelled order #%d.\\n", id);
}

static void print_book_side(Side side) {
    printf("%s ORDERS\\n", side == BUY ? "BUY" : "SELL");
    int printed = 0;

    /* Display price levels in best-price-first order. */
    int used[MAX_ORDERS] = {0};
    for (;;) {
        int best = -1;
        for (int i = 0; i < order_count; i++) {
            Order *o = &orders[i];
            if (used[i] || !o->active || o->quantity <= 0 || o->side != side)
                continue;
            if (best == -1) {
                best = i;
                continue;
            }
            Order *b = &orders[best];
            int better = side == BUY
                ? o->price_cents > b->price_cents
                : o->price_cents < b->price_cents;
            if (better || (o->price_cents == b->price_cents &&
                           o->sequence < b->sequence))
                best = i;
        }
        if (best == -1)
            break;

        used[best] = 1;
        printf("  #%d  ", orders[best].id);
        print_price(orders[best].price_cents);
        printf("  qty=%d\\n", orders[best].quantity);
        printed++;
    }

    if (!printed)
        printf("  (empty)\\n");
}

static void print_book(void) {
    printf("\\n========== ORDER BOOK ==========\\n");
    print_book_side(SELL);
    print_book_side(BUY);
    printf("=================================\\n\\n");
}

static void print_trades(void) {
    printf("\\nTRADE HISTORY\\n");
    if (trade_count == 0) {
        printf("  No trades yet.\\n");
        return;
    }
    for (int i = 0; i < trade_count; i++) {
        printf("  #%d: buy #%d / sell #%d | ", i + 1,
               trades[i].buy_id, trades[i].sell_id);
        print_price(trades[i].price_cents);
        printf(" x %d\\n", trades[i].quantity);
    }
}

static void help(void) {
    printf("Commands:\\n"
           "  BUY  price quantity   e.g. BUY 100.25 10\\n"
           "  SELL price quantity   e.g. SELL 100.30 5\\n"
           "  CANCEL order_id       e.g. CANCEL 2\\n"
           "  BOOK                  display outstanding orders\\n"
           "  TRADES                display executed trades\\n"
           "  HELP                  show commands\\n"
           "  QUIT                  exit\\n");
}

int main(int argc, char *argv[]) {
    FILE *input = stdin;
    char line[LINE_SIZE];

    if (argc > 2) {
        fprintf(stderr, "Usage: %s [commands.txt]\\n", argv[0]);
        return 1;
    }
    if (argc == 2) {
        input = fopen(argv[1], "r");
        if (!input) {
            perror(argv[1]);
            return 1;
        }
    }

    printf("MarketMicro — simple limit order book simulator\\n");
    help();

    while (fgets(line, sizeof(line), input)) {
        char command[16], price_text[32];
        int quantity, id, price;
        int fields;

        line[strcspn(line, "\\r\\n")] = '\\0';
        if (line[0] == '\\0' || line[0] == '#')
            continue;

        fields = sscanf(line, "%15s", command);
        if (fields != 1)
            continue;

        if (strcmp(command, "BUY") == 0 || strcmp(command, "SELL") == 0) {
            fields = sscanf(line, "%*s %31s %d", price_text, &quantity);
            if (fields != 2 || !parse_price(price_text, &price)) {
                fprintf(stderr, "Invalid order. Use BUY/SELL price quantity.\\n");
                continue;
            }
            submit_order(strcmp(command, "BUY") == 0 ? BUY : SELL, price, quantity);
        } else if (strcmp(command, "CANCEL") == 0) {
            if (sscanf(line, "%*s %d", &id) == 1)
                cancel_order(id);
            else
                fprintf(stderr, "Usage: CANCEL order_id\\n");
        } else if (strcmp(command, "BOOK") == 0) {
            print_book();
        } else if (strcmp(command, "TRADES") == 0) {
            print_trades();
        } else if (strcmp(command, "HELP") == 0) {
            help();
        } else if (strcmp(command, "QUIT") == 0) {
            break;
        } else {
            fprintf(stderr, "Unknown command. Type HELP.\\n");
        }
    }

    if (input != stdin)
        fclose(input);
    return 0;
}
