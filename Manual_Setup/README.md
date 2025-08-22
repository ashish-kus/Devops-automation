# VProfile Project Setup Guide

## Overview

VProfile is a multi-tier web application that demonstrates a complete DevOps stack setup using multiple services. This guide walks you through setting up a local development environment using Vagrant and VirtualBox.

## Architecture

The application consists of 5 main services deployed across separate VMs:

- **Web Service**: Nginx (Load balancer/Reverse proxy)
- **Application Server**: Tomcat (Java application server)
- **Message Broker**: RabbitMQ (Queuing service)
- **Caching Service**: Memcached (Database caching)
- **Database**: MySQL (Data persistence)

## Prerequisites

Before starting, ensure you have the following installed:

1. **Oracle VM VirtualBox** - Virtual machine hypervisor
2. **Vagrant** - VM provisioning and management tool
3. **Vagrant Hostmanager Plugin** - Automatically manages /etc/hosts entries

   ```bash
   vagrant plugin install vagrant-hostmanager
   ```

4. **Git Bash** (or equivalent terminal)

## Initial VM Setup

### 1. Clone and Prepare the Project

```bash
# Clone the repository
git clone <repository-url>
cd <repository-name>

# Switch to local branch
git checkout local

# Navigate to Vagrant configuration
cd vagrant/Manual_provisioning
```

### 2. Start All VMs

```bash
vagrant up
```

**Note**: This process may take considerable time depending on your system resources and internet speed. If the setup fails midway, simply run `vagrant up` again to resume.

The hostmanager plugin will automatically configure hostname resolution across all VMs.

## Service Configuration Order

**Important**: Services must be configured in this specific order due to dependencies:

1. MySQL (Database)
2. Memcached (Caching)
3. RabbitMQ (Message Broker)
4. Tomcat (Application Server)
5. Nginx (Web Server)

---

## 1. MySQL Database Setup

### Access the Database VM

```bash
vagrant ssh db01
sudo -i
```

### Verify Network Configuration

```bash
cat /etc/hosts
```

Ensure all VM hostnames and IP addresses are properly mapped.

### System Updates and Package Installation

```bash
# Update system packages
dnf update -y

# Install EPEL repository
dnf install epel-release -y

# Install required packages
dnf install git mariadb-server -y
```

### Configure MariaDB Service

```bash
# Start and enable MariaDB
systemctl start mariadb
systemctl enable mariadb

# Run security configuration
mysql_secure_installation
```

**Security Configuration Responses:**

- Set root password: `Y` (use: `admin123`)
- Remove anonymous users: `Y`
- Disallow root login remotely: `n`
- Remove test database: `Y`
- Reload privilege tables: `Y`

### Database and User Setup

```bash
# Connect to MySQL
mysql -u root -padmin123

# Create database and users
mysql> CREATE DATABASE accounts;
mysql> GRANT ALL PRIVILEGES ON accounts.* TO 'admin'@'localhost' IDENTIFIED BY 'admin123';
mysql> GRANT ALL PRIVILEGES ON accounts.* TO 'admin'@'%' IDENTIFIED BY 'admin123';
mysql> FLUSH PRIVILEGES;
mysql> EXIT;
```

### Initialize Database Schema

```bash
# Download application source code
cd /tmp/
git clone -b local https://github.com/hkhcoder/vprofile-project.git
cd vprofile-project

# Import database schema
mysql -u root -padmin123 accounts < src/main/resources/db_backup.sql

# Verify tables creation
mysql -u root -padmin123 accounts
mysql> SHOW TABLES;
mysql> EXIT;
```

### Configure Firewall

```bash
# Restart MariaDB
systemctl restart mariadb

# Configure firewall
systemctl start firewalld
systemctl enable firewalld
firewall-cmd --zone=public --add-port=3306/tcp --permanent
firewall-cmd --reload
systemctl restart mariadb
```

---

## 2. Memcached Setup

### Access Memcached VM

```bash
vagrant ssh mc01
sudo -i
```

### System Preparation

```bash
# Verify hosts configuration
cat /etc/hosts

# Update system
dnf update -y

# Install EPEL repository
sudo dnf install epel-release -y
```

### Install and Configure Memcached

```bash
# Install Memcached
sudo dnf install memcached -y

# Start and enable service
sudo systemctl start memcached
sudo systemctl enable memcached
sudo systemctl status memcached

# Configure to listen on all interfaces
sed -i 's/127.0.0.1/0.0.0.0/g' /etc/sysconfig/memcached
sudo systemctl restart memcached
```

### Firewall Configuration

```bash
# Enable firewall
systemctl start firewalld
systemctl enable firewalld

# Open required ports
firewall-cmd --add-port=11211/tcp
firewall-cmd --runtime-to-permanent
firewall-cmd --add-port=11111/udp
firewall-cmd --runtime-to-permanent

# Start Memcached daemon
sudo memcached -p 11211 -U 11111 -u memcached -d
```

---

## 3. RabbitMQ Setup

### Access RabbitMQ VM

```bash
vagrant ssh rmq01
sudo -i
```

### System Preparation

```bash
# Verify hosts configuration
cat /etc/hosts

# Update system
dnf update -y

# Install EPEL repository
dnf install epel-release -y
```

### Install RabbitMQ

```bash
# Install dependencies
sudo dnf install wget -y

# Add RabbitMQ repository and install
dnf -y install centos-release-rabbitmq-38
dnf --enablerepo=centos-rabbitmq-38 -y install rabbitmq-server

# Enable and start service
systemctl enable --now rabbitmq-server
```

### Configure RabbitMQ Users

```bash
# Configure to allow network connections
sudo sh -c 'echo "[{rabbit, [{loopback_users, []}]}]." > /etc/rabbitmq/rabbitmq.config'

# Create admin user
sudo rabbitmqctl add_user test test
sudo rabbitmqctl set_user_tags test administrator
rabbitmqctl set_permissions -p / test ".*" ".*" ".*"

# Restart service
sudo systemctl restart rabbitmq-server
```

### Firewall Configuration

```bash
# Enable firewall
sudo systemctl start firewalld
sudo systemctl enable firewalld

# Open RabbitMQ port
firewall-cmd --add-port=5672/tcp
firewall-cmd --runtime-to-permanent

# Verify service status
sudo systemctl status rabbitmq-server
```

---

## 4. Tomcat Application Server Setup

### Access Tomcat VM

```bash
vagrant ssh app01
sudo -i
```

### System Preparation

```bash
# Verify hosts configuration
cat /etc/hosts

# Update system
dnf update -y
dnf install epel-release -y
```

### Install Java and Dependencies

```bash
# Install OpenJDK 17
dnf -y install java-17-openjdk java-17-openjdk-devel

# Install additional tools
dnf install git wget -y
```

### Install and Configure Tomcat

```bash
# Download Tomcat
cd /tmp/
wget https://archive.apache.org/dist/tomcat/tomcat-10/v10.1.26/bin/apache-tomcat-10.1.26.tar.gz
tar xzvf apache-tomcat-10.1.26.tar.gz

# Create tomcat user
useradd --home-dir /usr/local/tomcat --shell /sbin/nologin tomcat

# Install Tomcat
cp -r /tmp/apache-tomcat-10.1.26/* /usr/local/tomcat/
chown -R tomcat.tomcat /usr/local/tomcat
```

### Create Systemd Service

```bash
# Create service file
vi /etc/systemd/system/tomcat.service
```

**Service file content:**

```ini
[Unit]
Description=Tomcat
After=network.target

[Service]
User=tomcat
Group=tomcat
WorkingDirectory=/usr/local/tomcat
Environment=JAVA_HOME=/usr/lib/jvm/jre
Environment=CATALINA_PID=/var/tomcat/%i/run/tomcat.pid
Environment=CATALINA_HOME=/usr/local/tomcat
Environment=CATALINE_BASE=/usr/local/tomcat
ExecStart=/usr/local/tomcat/bin/catalina.sh run
ExecStop=/usr/local/tomcat/bin/shutdown.sh
RestartSec=10
Restart=always

[Install]
WantedBy=multi-user.target
```

### Start Tomcat Service

```bash
# Reload systemd and start service
systemctl daemon-reload
systemctl start tomcat
systemctl enable tomcat
```

### Configure Firewall

```bash
systemctl start firewalld
systemctl enable firewalld
firewall-cmd --zone=public --add-port=8080/tcp --permanent
firewall-cmd --reload
```

### Application Build and Deployment

#### Install Maven

```bash
cd /tmp/
wget https://archive.apache.org/dist/maven/maven-3/3.9.9/binaries/apache-maven-3.9.9-bin.zip
unzip apache-maven-3.9.9-bin.zip
cp -r apache-maven-3.9.9 /usr/local/maven3.9
export MAVEN_OPTS="-Xmx512m"
```

#### Download and Configure Application

```bash
# Clone source code
git clone -b local https://github.com/hkhcoder/vprofile-project.git
cd vprofile-project

# Update application configuration
vim src/main/resources/application.properties
# Update with your backend server details (database, memcached, rabbitmq hostnames)
```

#### Build and Deploy

```bash
# Build application
/usr/local/maven3.9/bin/mvn install

# Deploy to Tomcat
systemctl stop tomcat
rm -rf /usr/local/tomcat/webapps/ROOT*
cp target/vprofile-v2.war /usr/local/tomcat/webapps/ROOT.war
chown tomcat.tomcat /usr/local/tomcat/webapps -R
systemctl start tomcat
systemctl restart tomcat
```

---

## 5. Nginx Web Server Setup

### Access Nginx VM

```bash
vagrant ssh web01
sudo -i
```

### System Preparation

```bash
# Verify hosts configuration
cat /etc/hosts

# Update system (Ubuntu/Debian commands)
apt update
apt upgrade -y
```

### Install and Configure Nginx

```bash
# Install Nginx
apt install nginx -y

# Create application configuration
vi /etc/nginx/sites-available/vproapp
```

**Nginx configuration content:**

```nginx
upstream vproapp {
    server app01:8080;
}

server {
    listen 80;
    location / {
        proxy_pass http://vproapp;
    }
}
```

### Enable Configuration

```bash
# Remove default configuration
rm -rf /etc/nginx/sites-enabled/default

# Enable new configuration
ln -s /etc/nginx/sites-available/vproapp /etc/nginx/sites-enabled/vproapp

# Restart Nginx
systemctl restart nginx
```

---

## Verification and Testing

After completing all setups:

1. **Check service status** on each VM:

   ```bash
   systemctl status <service-name>
   ```

2. **Test connectivity** between services using telnet or nc

3. **Access the application** through the web01 VM's IP address

4. **Monitor logs** for any errors:

   ```bash
   tail -f /var/log/<service>/error.log
   ```

## Troubleshooting Tips

- **Service startup issues**: Check system logs using `journalctl -u <service-name>`
- **Network connectivity**: Verify /etc/hosts entries and firewall rules
- **Permission issues**: Ensure correct ownership of files and directories
- **Port conflicts**: Verify no other services are using the same ports

## Security Considerations

This setup is for **development/testing purposes only**. For production:

- Change default passwords
- Configure SSL/TLS certificates
- Implement proper firewall rules
- Enable audit logging
- Regular security updates

## Summary

This guide sets up a complete multi-tier application stack demonstrating:

- Database persistence with MySQL
- Application caching with Memcached
- Message queuing with RabbitMQ
- Java application hosting with Tomcat
- Load balancing and reverse proxy with Nginx

The setup provides hands-on experience with enterprise application architecture and DevOps practices.
