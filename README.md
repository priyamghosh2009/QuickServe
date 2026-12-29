
# QuickServe 🚀

**A lightweight static Windows Service for hassle-free frontend development.**

QuickServe is a lightweight Windows Service designed to help students get started with frontend development without worrying about configuring web servers or setting up complex development environments.

It allows students to write and organize their static frontend code inside a dedicated `D:\Websites` directory and instantly access their projects through a browser using localhost.

## ✨ Features

- **Simple Project Hosting:** Host static websites directly from the `D:\Websites` directory.
- **No Complex Configuration:** No need to manually configure IIS, Apache, or other web servers.
- **Windows Service:** Runs as a Windows Service, making hosting available in the background.
- **Folder-Based Routing:** Each folder inside `D:\Websites` is accessible through its own URL.
- **Student Friendly:** Provides a simple environment for practicing HTML, CSS, JavaScript, and other frontend technologies.
- **Local Development:** Websites are accessible through localhost without requiring an internet connection.

## 📁 Project Directory Structure

QuickServe uses `D:\Websites` as its root directory.

Students can create individual folders for their frontend projects.

```text
D:\Websites
│
├── portfolio
│   ├── index.html
│   ├── style.css
│   └── script.js
│
├── calculator
│   ├── index.html
│   ├── style.css
│   └── script.js
│
├── landing-page
│   ├── index.html
│   ├── css
│   │   └── style.css
│   └── js
│       └── app.js
│
└── college-project
    ├── index.html
    └── assets
        └── logo.png
```

## 🌐 Accessing Your Websites

QuickServe serves each project folder through the following URL pattern:

```text
http://localhost:5000/<folder-name>/
```

### Examples

| Project Folder | Browser URL |
|---|---|
| `portfolio` | http://localhost:5000/portfolio/ |
| `calculator` | http://localhost:5000/calculator/ |
| `landing-page` | http://localhost:5000/landing-page/ |
| `college-project` | http://localhost:5000/college-project/ |

Simply create a folder, add your static frontend files, and open the corresponding URL in your browser.

## 🚀 Getting Started

### 1. Create Your Project Folder

Navigate to:

```text
D:\Websites
```

Create a folder for your project.

For example:

```text
D:\Websites\my-first-website
```

### 2. Write Your Frontend Code

Create an `index.html` file inside your project folder.

Example:

```html
<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>My First Website</title>
</head>
<body>
    <h1>Hello, QuickServe! 🚀</h1>
    <p>My frontend development journey starts here.</p>
</body>
</html>
```

### 3. Open Your Website

Open your browser and navigate to:

```text
http://localhost:5000/my-first-website/
```

That's it! Your website is now accessible locally through QuickServe.

## 🛠️ Supported Technologies

QuickServe is intended for static frontend development. Students can use:

- HTML5
- CSS3
- JavaScript
- Bootstrap
- Tailwind CSS (precompiled CSS)
- jQuery
- Static assets such as images, fonts, and icons
- Other frontend libraries and frameworks when their output is available as static files

> **Note:** QuickServe serves static content. It does not execute backend code such as PHP, Python, Node.js, or database queries.

## ⚙️ Service Information

| Property | Value |
|---|---|
| Application Name | QuickServe |
| Application Type | Static Windows Service |
| Hosting Directory | `D:\Websites` |
| Host | `localhost` |
| Port | `5000` |
| URL Pattern | `http://localhost:5000/<folder-name>/` |
| Primary Audience | Students and Frontend Developers |

## 💡 Why QuickServe?

Setting up a development server can sometimes become an unnecessary hurdle for students who are just learning frontend development.

QuickServe eliminates that initial complexity by providing a shared local hosting environment.

Students can focus on what matters:

- Writing HTML.
- Styling with CSS.
- Building interactive interfaces with JavaScript.
- Experimenting with frontend libraries.
- Creating and testing their own websites.

**Write your code. Save your files. Refresh your browser. Keep building!**


## 👨‍💻 Authors

QuickServe is developed and maintained by:

- **Priyam Ghosh** – Project Developer

Contributions, suggestions, and feedback are always welcome!

---

*QuickServe — Making Frontend Development Simple for Everyone.*