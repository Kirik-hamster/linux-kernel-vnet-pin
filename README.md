# Linux Kernel Virtual Network Module

Тестовое задание: модуль ядра для создания виртуального интерфейса с настройкой IP через procfs и ответом на ICMP Echo Request (ping).

## Сборка и запуск

1. **Сборка модуля:**
   ```bash
   make
   ```

2. **Загрузка модуля:**
   ```bash
   sudo insmod vnet_module.ko
   ```

3. **Настройка интерфейса:**
   ```bash
   # Активация
   sudo ip link set myvirt0 up
   # Назначение IP (должен совпадать с тем, что в procfs)
   sudo ip addr add 1.2.3.4/24 dev myvirt0
   # Отключение фильтрации обратного пути (для корректной обработки ответа)
   sudo sysctl -w net.ipv4.conf.myvirt0.rp_filter=0
   ```

4. **Конфигурация через procfs:**
   ```bash
   echo "1.2.3.4" | sudo tee /proc/my_virt_ip
   ```

## Тестирование

Проверка ответа на пинг:
```bash
ping 1.2.3.4 -c 4
```

## Удаление модуля
```bash
sudo rmmod vnet_module
make clean
```