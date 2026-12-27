import os
import subprocess
import threading
import tkinter as tk
from tkinter import filedialog, messagebox, scrolledtext, simpledialog


class GalleryGUI:
	"""
	External Tkinter GUI that runs Gallery.exe as a child process and communicates
	with it over stdin/stdout pipes.
	"""

	def __init__(self, root: tk.Tk) -> None:
		"""
		Initializes the GUI layout and starts the Gallery.exe backend process.
		input: root - the main Tkinter window
		output: none
		"""
		self.root = root
		self.root.title("Gallery Manager")
		self.root.geometry("920x620")
		self.root.protocol("WM_DELETE_WINDOW", self.on_close)

		self.process = None
		self.reader_thread = None

		self._build_layout()
		self._start_backend()

	def _build_layout(self) -> None:
		"""
		Creates the sidebar command buttons and the live output console area.
		input: none
		output: none
		"""
		main_frame = tk.Frame(self.root, padx=10, pady=10)
		main_frame.pack(fill=tk.BOTH, expand=True)

		# Left panel: categorized action buttons
		left_panel = tk.Frame(main_frame, width=260)
		left_panel.pack(side=tk.LEFT, fill=tk.Y, padx=(0, 10))

		self._add_section(left_panel, "Users", [
			("Add User", self.cmd_add_user),
			("Remove User", self.cmd_remove_user),
			("List Users", lambda: self._send_lines(["16"])),
			("User Statistics", self.cmd_user_statistics),
		])

		self._add_section(left_panel, "Albums", [
			("Create Album", self.cmd_create_album),
			("Open Album", self.cmd_open_album),
			("Close Album", lambda: self._send_lines(["3"])),
			("Delete Album", self.cmd_delete_album),
			("List Albums", lambda: self._send_lines(["5"])),
			("Albums of User", self.cmd_list_albums_of_user),
		])

		self._add_section(left_panel, "Pictures & Tags (Open Album)", [
			("Add Picture", self.cmd_add_picture),
			("Remove Picture", self.cmd_remove_picture),
			("Show Picture", self.cmd_show_picture),
			("List Pictures", lambda: self._send_lines(["10"])),
			("Tag User", self.cmd_tag_user),
			("Untag User", self.cmd_untag_user),
			("List Tags", self.cmd_list_tags),
			("Toggle Read-Only", self.cmd_change_permission),
			("Copy Picture", self.cmd_copy_picture),
			("Create Mosaic", self.cmd_create_mosaic),
		])

		self._add_section(left_panel, "Queries", [
			("Top Tagged User", lambda: self._send_lines(["18"])),
			("Top Tagged Picture", lambda: self._send_lines(["19"])),
			("Pictures Tagged User", self.cmd_pictures_tagged_user),
		])

		# Right panel: live output from Gallery.exe
		right_panel = tk.Frame(main_frame)
		right_panel.pack(side=tk.RIGHT, fill=tk.BOTH, expand=True)

		header = tk.Frame(right_panel)
		header.pack(fill=tk.X, pady=(0, 5))

		tk.Label(header, text="Gallery Output", font=("Segoe UI", 11, "bold")).pack(side=tk.LEFT)
		tk.Button(header, text="Clear Output", command=self._clear_output).pack(side=tk.RIGHT)

		self.output_box = scrolledtext.ScrolledText(
			right_panel,
			state=tk.DISABLED,
			font=("Consolas", 10),
			bg="#1e1e1e",
			fg="#e6e6e6",
			wrap=tk.WORD,
		)
		self.output_box.pack(fill=tk.BOTH, expand=True)

	def _add_section(self, parent: tk.Frame, title: str, buttons: list[tuple[str, callable]]) -> None:
		"""
		Adds a labeled group of buttons arranged in a 2-column grid.
		input: parent - container frame, title - group header text, buttons - list of (label, callback)
		output: none
		"""
		group = tk.LabelFrame(parent, text=title, padx=6, pady=4)
		group.pack(fill=tk.X, pady=4)

		for idx, (label, callback) in enumerate(buttons):
			btn = tk.Button(group, text=label, width=16, command=callback)
			btn.grid(row=idx // 2, column=idx % 2, padx=3, pady=2, sticky="ew")

	def _find_gallery_exe(self) -> str | None:
		"""
		Searches common Visual Studio output folders for Gallery.exe.
		If not found automatically, prompts the user to locate the executable.
		input: none
		output: path to Gallery.exe or None if canceled
		"""
		script_dir = os.path.dirname(os.path.abspath(__file__))
		candidates = [
			os.path.join(script_dir, "x64", "Debug", "Gallery.exe"),
			os.path.join(script_dir, "x64", "Release", "Gallery.exe"),
			os.path.join(script_dir, "Debug", "Gallery.exe"),
			os.path.join(script_dir, "Release", "Gallery.exe"),
			os.path.join(script_dir, "Gallery.exe"),
		]

		for path in candidates:
			if os.path.isfile(path):
				return path

		return filedialog.askopenfilename(
			title="Select Gallery.exe",
			filetypes=[("Executable files", "*.exe")],
		) or None

	def _start_backend(self) -> None:
		"""
		Launches Gallery.exe with redirected stdin/stdout pipes and starts a background reader thread.
		input: none
		output: none
		"""
		exe_path = self._find_gallery_exe()
		if not exe_path:
			messagebox.showerror("Error", "Gallery.exe was not found. Build the C++ project first.")
			self.root.destroy()
			return

		# Run Gallery.exe from the Gallery folder so Gallery.VC.db and mosaic.py are resolved cleanly
		work_dir = os.path.dirname(os.path.abspath(__file__))

		# Redirect stdin/stdout/stderr to pipes so the GUI can send commands and read output
		self.process = subprocess.Popen(
			[exe_path],
			cwd=work_dir,
			stdin=subprocess.PIPE,
			stdout=subprocess.PIPE,
			stderr=subprocess.STDOUT,
			text=True,
			bufsize=1,
		)

		# Daemon thread reads stdout continuously so blocking calls never freeze the Tkinter UI
		self.reader_thread = threading.Thread(target=self._read_output_loop, daemon=True)
		self.reader_thread.start()

	def _read_output_loop(self) -> None:
		"""
		Continuously reads characters from Gallery.exe stdout and schedules UI updates on the main thread.
		input: none
		output: none
		"""
		if not self.process or not self.process.stdout:
			return

		while True:
			chunk = self.process.stdout.read(1)
			if not chunk:
				break
			# Tkinter widgets must only be updated from the main UI thread
			self.root.after(0, self._append_output, chunk)

	def _append_output(self, text: str) -> None:
		"""
		Appends text to the read-only output console widget and scrolls to the bottom.
		input: text - string to append
		output: none
		"""
		self.output_box.config(state=tk.NORMAL)
		self.output_box.insert(tk.END, text)
		self.output_box.see(tk.END)
		self.output_box.config(state=tk.DISABLED)

	def _clear_output(self) -> None:
		"""
		Clears all text currently shown in the output console widget.
		input: none
		output: none
		"""
		self.output_box.config(state=tk.NORMAL)
		self.output_box.delete("1.0", tk.END)
		self.output_box.config(state=tk.DISABLED)

	def _send_lines(self, lines: list[str]) -> None:
		"""
		Sends a sequence of input lines to Gallery.exe stdin and flushes the pipe.
		input: lines - list of strings (command number followed by prompt answers)
		output: none
		"""
		if not self.process or self.process.poll() is not None or not self.process.stdin:
			messagebox.showerror("Error", "Gallery backend process is not running.")
			return

		payload = "\n".join(lines) + "\n"
		self.process.stdin.write(payload)
		self.process.stdin.flush()

	def _ask_required(self, title: str, prompt: str) -> str | None:
		"""
		Displays a dialog asking for a non-empty text input from the user.
		input: title - dialog title, prompt - message shown to the user
		output: stripped string or None if canceled/empty
		"""
		value = simpledialog.askstring(title, prompt, parent=self.root)
		if value is None or not value.strip():
			return None
		return value.strip()

	# ---- User Commands ----

	def cmd_add_user(self) -> None:
		"""Prompts for a user name and sends the Add User command (14). input: none, output: none"""
		name = self._ask_required("Add User", "Enter user name:")
		if name:
			self._send_lines(["14", name])

	def cmd_remove_user(self) -> None:
		"""Prompts for a user ID and sends the Remove User command (15). input: none, output: none"""
		user_id = self._ask_required("Remove User", "Enter user ID:")
		if user_id:
			self._send_lines(["15", user_id])

	def cmd_user_statistics(self) -> None:
		"""Prompts for a user ID and sends the User Statistics command (17). input: none, output: none"""
		user_id = self._ask_required("User Statistics", "Enter user ID:")
		if user_id:
			self._send_lines(["17", user_id])

	# ---- Album Commands ----

	def cmd_create_album(self) -> None:
		"""Prompts for user ID and album name and sends Create Album (1). input: none, output: none"""
		user_id = self._ask_required("Create Album", "Enter owner user ID:")
		if not user_id:
			return
		album_name = self._ask_required("Create Album", "Enter album name:")
		if album_name:
			self._send_lines(["1", user_id, album_name])

	def cmd_open_album(self) -> None:
		"""Prompts for user ID and album name and sends Open Album (2). input: none, output: none"""
		user_id = self._ask_required("Open Album", "Enter owner user ID:")
		if not user_id:
			return
		album_name = self._ask_required("Open Album", "Enter album name:")
		if album_name:
			self._send_lines(["2", user_id, album_name])

	def cmd_delete_album(self) -> None:
		"""Prompts for user ID and album name and sends Delete Album (4). input: none, output: none"""
		user_id = self._ask_required("Delete Album", "Enter owner user ID:")
		if not user_id:
			return
		album_name = self._ask_required("Delete Album", "Enter album name:")
		if album_name:
			self._send_lines(["4", user_id, album_name])

	def cmd_list_albums_of_user(self) -> None:
		"""Prompts for user ID and sends List Albums of User (6). input: none, output: none"""
		user_id = self._ask_required("Albums of User", "Enter user ID:")
		if user_id:
			self._send_lines(["6", user_id])

	# ---- Picture & Tag Commands ----

	def cmd_add_picture(self) -> None:
		"""Prompts for picture name and file path and sends Add Picture (7). input: none, output: none"""
		pic_name = self._ask_required("Add Picture", "Enter picture name:")
		if not pic_name:
			return
		pic_path = filedialog.askopenfilename(title="Select Picture File")
		if pic_path:
			self._send_lines(["7", pic_name, os.path.normpath(pic_path)])

	def cmd_remove_picture(self) -> None:
		"""Prompts for picture name and sends Remove Picture (8). input: none, output: none"""
		pic_name = self._ask_required("Remove Picture", "Enter picture name:")
		if pic_name:
			self._send_lines(["8", pic_name])

	def cmd_show_picture(self) -> None:
		"""Prompts for picture name and viewer choice (1=Paint, 2=IrfanView) and sends Show Picture (9). input: none, output: none"""
		pic_name = self._ask_required("Show Picture", "Enter picture name:")
		if not pic_name:
			return
		viewer = self._ask_required("Select Viewer", "Choose viewer (1 = Paint, 2 = IrfanView):")
		if viewer:
			self._send_lines(["9", pic_name, viewer])

	def cmd_tag_user(self) -> None:
		"""Prompts for picture name and user ID and sends Tag User (11). input: none, output: none"""
		pic_name = self._ask_required("Tag User", "Enter picture name:")
		if not pic_name:
			return
		user_id = self._ask_required("Tag User", "Enter user ID to tag:")
		if user_id:
			self._send_lines(["11", pic_name, user_id])

	def cmd_untag_user(self) -> None:
		"""Prompts for picture name and user ID and sends Untag User (12). input: none, output: none"""
		pic_name = self._ask_required("Untag User", "Enter picture name:")
		if not pic_name:
			return
		user_id = self._ask_required("Untag User", "Enter user ID to untag:")
		if user_id:
			self._send_lines(["12", pic_name, user_id])

	def cmd_list_tags(self) -> None:
		"""Prompts for picture name and sends List Tags (13). input: none, output: none"""
		pic_name = self._ask_required("List Tags", "Enter picture name:")
		if pic_name:
			self._send_lines(["13", pic_name])

	def cmd_change_permission(self) -> None:
		"""Prompts for picture name and sends Change Picture Permission (21). input: none, output: none"""
		pic_name = self._ask_required("Toggle Read-Only", "Enter picture name:")
		if pic_name:
			self._send_lines(["21", pic_name])

	def cmd_copy_picture(self) -> None:
		"""Prompts for picture name and sends Copy Picture (22). input: none, output: none"""
		pic_name = self._ask_required("Copy Picture", "Enter picture name:")
		if pic_name:
			self._send_lines(["22", pic_name])

	def cmd_create_mosaic(self) -> None:
		"""Prompts for picture name, output name, and tiles folder, then sends Create Mosaic (23). input: none, output: none"""
		pic_name = self._ask_required("Create Mosaic", "Enter source picture name:")
		if not pic_name:
			return
		output_name = self._ask_required("Create Mosaic", "Enter new mosaic picture name:")
		if not output_name:
			return
		tiles_dir = filedialog.askdirectory(title="Select Tiles Folder")
		if tiles_dir:
			self._send_lines(["23", pic_name, output_name, os.path.normpath(tiles_dir)])

	# ---- Query Commands ----

	def cmd_pictures_tagged_user(self) -> None:
		"""Prompts for user ID and sends Pictures Tagged User (20). input: none, output: none"""
		user_id = self._ask_required("Pictures Tagged User", "Enter user ID:")
		if user_id:
			self._send_lines(["20", user_id])

	def on_close(self) -> None:
		"""
		Gracefully exits Gallery.exe (command 99) and closes the GUI window.
		input: none
		output: none
		"""
		if self.process and self.process.poll() is None:
			try:
				self._send_lines(["99"])
				self.process.wait(timeout=2)
			except Exception:
				self.process.terminate()
		self.root.destroy()


def main() -> None:
	"""
	Entry point - creates the Tkinter root window and starts the Gallery GUI event loop.
	input: none
	output: none
	"""
	root = tk.Tk()
	GalleryGUI(root)
	root.mainloop()


if __name__ == "__main__":
	main()
