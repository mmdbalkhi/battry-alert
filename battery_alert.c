#include <libnotify/notify.h>
#include <linux/netlink.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#define UEVENT_BUFFER_SIZE 2048
#define BAT_CAP_PATH "/sys/class/power_supply/BAT0/capacity"
#define AC_ONLINE_PATH "/sys/class/power_supply/AC/online"

volatile sig_atomic_t running = 1;

int last_notified_level = 101;
void handle_signal(int sig) {
  printf("\nSignal %d received, shutting down.\n", sig);
  running = 0;
}

int read_int_from_file(const char *path) {
  FILE *f = fopen(path, "r");
  if (!f) {
    perror("Failed to open file");
    return -1;
  }

  int val = -1;
  if (fscanf(f, "%d", &val) != 1) {
    fprintf(stderr, "Failed to read integer from %s\n", path);
    val = -1;
  }

  fclose(f);
  return val;
}

int get_battery_capacity() { return read_int_from_file(BAT_CAP_PATH); }

int is_ac_online() { return read_int_from_file(AC_ONLINE_PATH); }

void send_notification(const char *summary, const char *body) {
  NotifyNotification *n = notify_notification_new(summary, body, NULL);
  if (!n) {
    fprintf(stderr, "Failed to create notification\n");
    return;
  }

  notify_notification_set_urgency(n, NOTIFY_URGENCY_CRITICAL);
  notify_notification_show(n, NULL);
  g_object_unref(G_OBJECT(n));
}

void check_battery_status() {
  if (is_ac_online() == 1) {
    last_notified_level = 101;
    return;
  }

  int capacity = get_battery_capacity();
  if (capacity < 0) {
    return;
  }

  if (capacity <= 5 && last_notified_level > 5) {
    send_notification("Battery Critical",
                      "Battery level is critically low (5%)!");
    last_notified_level = 5;
  } else if (capacity <= 10 && last_notified_level > 10) {
    send_notification("Battery Warning", "Battery level is low (10%)");
    last_notified_level = 10;
  } else if (capacity <= 20 && last_notified_level > 20) {
    send_notification("Battery Warning", "Battery level is low (20%)");
    last_notified_level = 20;
  } else if (capacity <= 30 && last_notified_level > 30) {
    send_notification("Battery Warning", "Battery level is low (30%)");
    last_notified_level = 30;
  }
}

int main() {
  if (!notify_init("battery-alert-daemon")) {
    fprintf(stderr, "Failed to initialize libnotify\n");
    return EXIT_FAILURE;
  }

  signal(SIGINT, handle_signal);
  signal(SIGTERM, handle_signal);

  struct sockaddr_nl addr;
  memset(&addr, 0, sizeof(addr));
  addr.nl_family = AF_NETLINK;
  addr.nl_pid = getpid();
  addr.nl_groups = 1;
  int sock = socket(PF_NETLINK, SOCK_RAW, NETLINK_KOBJECT_UEVENT);
  if (sock < 0) {
    perror("socket");
    notify_uninit();
    return EXIT_FAILURE;
  }

  if (bind(sock, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
    perror("bind");
    close(sock);
    notify_uninit();
    return EXIT_FAILURE;
  }

  printf("Listening for power supply uevents...\n");
  check_battery_status();

  while (running) {
    char buffer[UEVENT_BUFFER_SIZE * 2] = {0};
    ssize_t len = recv(sock, &buffer, sizeof(buffer), 0);
    if (len < 0) {
      if (running)
        perror("recv");
      continue;
    }

    int i = 0;
    while (i < len) {
      const char *msg = buffer + i;
      if (strstr(msg, "power_supply")) {
        check_battery_status();
        break;
      }
      i += strlen(msg) + 1;
    }
  }

  close(sock);
  notify_uninit();

  return EXIT_SUCCESS;
}
